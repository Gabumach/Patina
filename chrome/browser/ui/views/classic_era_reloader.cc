// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/classic_era_reloader.h"

#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/files/file_path_watcher.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/location.h"
#include "base/logging.h"
#include "base/memory/scoped_refptr.h"
#include "base/no_destructor.h"
#include "base/task/bind_post_task.h"
#include "base/task/sequenced_task_runner.h"
#include "base/task/thread_pool.h"
#include "base/threading/sequence_bound.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "build/build_config.h"
#include "chrome/browser/ui/browser_window.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/classic_era/classic_controls.h"
#include "chrome/browser/ui/classic_era/classic_player.h"
#include "chrome/browser/ui/classic_era/dark_mode.h"
#include "chrome/browser/ui/classic_era/era_pictures.h"
#include "chrome/browser/ui/tabs/public/tab_features.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/browser_widget.h"
#include "chrome/browser/ui/views/toolbar/toolbar_view.h"
#include "chrome/browser/ui/views/zoom/zoom_view_controller.h"
#include "chrome/browser/ui/webui/classic_pages/classic_pages.h"
#include "chrome/common/webui_url_constants.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_entry.h"
#include "content/public/browser/reload_type.h"
#include "content/public/browser/web_contents.h"
#include "content/public/common/page_type.h"
#include "content/public/common/url_constants.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_files.h"
#include "ui/classic/look.h"
#include "ui/native_theme/native_theme.h"
#include "ui/views/view.h"
#include "ui/views/views_delegate.h"
#include "ui/views/widget/root_view.h"
#include "ui/views/widget/widget.h"
#include "url/gurl.h"

#if BUILDFLAG(IS_WIN)
#include <windows.h>

#include "ui/views/win/hwnd_util.h"
#endif

namespace classic {

namespace {

// Editors save in several steps, and you may be copying a whole folder: wait
// until nothing has happened for a moment.
constexpr base::TimeDelta kQuietTime = base::Milliseconds(200);
// A file with a mistake gets a second chance: maybe it was only half saved.
constexpr base::TimeDelta kSecondChance = base::Milliseconds(600);

// Lives on a background thread.
class FolderWatcher {
 public:
  FolderWatcher(const base::FilePath& folder, base::RepeatingClosure changed) {
    // A chrome.exe that's somewhere else has no "classic" folder.
    if (!base::PathExists(folder.DirName())) {
      return;
    }
    const bool started = watcher_.Watch(
        folder, base::FilePathWatcher::Type::kRecursive,
        base::BindRepeating(
            [](const base::RepeatingClosure& changed, const base::FilePath&,
               bool error) { changed.Run(); },
            std::move(changed)));
    if (!started) {
      LOG(ERROR) << "Classic: can't watch " << folder;
    }
  }

 private:
  base::FilePathWatcher watcher_;
};

void UpdateLayoutOf(views::View* view) {
  view->InvalidateLayout();
  view->SchedulePaint();
  for (views::View* child : view->children()) {
    UpdateLayoutOf(child);
  }
}

// Numbers, colors or pictures changed: the same as when Windows changes its
// colors, and then measure everything again.
void RefreshWindows() {
  // Also makes all colors again.
  ui::NativeTheme::GetInstanceForNativeUi()->NotifyOnNativeThemeUpdated();

  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [](BrowserWindowInterface* browser) {
        BrowserView* const view =
            BrowserView::GetBrowserViewForBrowser(browser);
        if (!view || !view->GetWidget()) {
          return true;
        }
        if (view->toolbar()) {
          view->toolbar()->UpdateClassicEra();
        }
        TabStripModel* const tabs = browser->GetTabStripModel();
        for (int i = 0; i < tabs->count(); ++i) {
          // Null for a tab that was never shown.
          if (auto* const zoom = tabs->GetTabAtIndex(i)
                                     ->GetTabFeatures()
                                     ->zoom_view_controller()) {
            zoom->UpdatePageActionIconVisibility(/*is_bubble_visible=*/false);
          }
        }
        // The window and what belongs to it, like the find bar.
        views::Widget::Widgets widgets = views::Widget::GetAllChildWidgets(
            view->GetWidget()->GetNativeView());
        widgets.insert(view->GetWidget());
        for (views::Widget* widget : widgets) {
          // Not Widget::ThemeChanged(): that does nothing if the theme is still
          // the same one, and it is.
          static_cast<views::internal::RootView*>(widget->GetRootView())
              ->ThemeChanged();
          UpdateLayoutOf(widget->GetRootView());
        }
        return true;
      });
}

// The window gets a new frame, like when a theme brings one.
void ChangeFrames() {
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [](BrowserWindowInterface* browser) {
        BrowserView* const view =
            BrowserView::GetBrowserViewForBrowser(browser);
        if (view && view->browser_widget()) {
          view->browser_widget()->UserChangedTheme(
              BrowserThemeChangeType::kBrowserTheme);
        }
        return true;
      });
}

// The name in the title, and the icon in the taskbar.
void RenameWindows() {
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [](BrowserWindowInterface* browser) {
        BrowserView* const view =
            BrowserView::GetBrowserViewForBrowser(browser);
        if (!view || !view->GetWidget()) {
          return true;
        }
        view->GetWidget()->UpdateWindowTitle();
        view->GetWidget()->UpdateWindowIcon();
#if BUILDFLAG(IS_WIN)
        // Normal windows have no icon of their own, only the logo that they got
        // when they were made.
        if (view->GetWindowIcon().IsEmpty()) {
          const HWND window = views::HWNDForWidget(view->GetWidget());
          const auto* delegate = views::ViewsDelegate::GetInstance();
          ::SendMessage(
              window, WM_SETICON, ICON_BIG,
              reinterpret_cast<LPARAM>(delegate->GetDefaultWindowIcon()));
          ::SendMessage(
              window, WM_SETICON, ICON_SMALL,
              reinterpret_cast<LPARAM>(delegate->GetSmallWindowIcon()));
        }
#endif
        return true;
      });
}

// Reloads the tabs that show one of these pages: "history" for chrome://history.
void ReloadPages(const std::set<std::string>& hosts) {
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [&hosts](BrowserWindowInterface* browser) {
        TabStripModel* const tabs = browser->GetTabStripModel();
        for (int i = 0; i < tabs->count(); ++i) {
          content::WebContents* const tab = tabs->GetWebContentsAt(i);
          // The new tab page's address is chrome://newtab, and what's really
          // shown there chrome://classic-ntp.
          for (const GURL& url :
               {tab->GetLastCommittedURL(), tab->GetVisibleURL()}) {
            if (url.SchemeIs(content::kChromeUIScheme) &&
                hosts.contains(url.GetHost())) {
              tab->GetController().Reload(content::ReloadType::BYPASSING_CACHE,
                                          /*check_for_repost=*/false);
              break;
            }
          }
        }
        return true;
      });
}

// Reloads the tabs that show an error, to show it in the new way.
void ReloadErrorPages() {
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [](BrowserWindowInterface* browser) {
        TabStripModel* const tabs = browser->GetTabStripModel();
        for (int i = 0; i < tabs->count(); ++i) {
          content::NavigationController& controller =
              tabs->GetWebContentsAt(i)->GetController();
          content::NavigationEntry* const entry =
              controller.GetLastCommittedEntry();
          // Not if that would send a form again.
          if (entry && entry->GetPageType() == content::PAGE_TYPE_ERROR &&
              !entry->GetHasPostData()) {
            controller.Reload(content::ReloadType::NORMAL,
                              /*check_for_repost=*/true);
          }
        }
        return true;
      });
}

// The keys whose values aren't the same in both.
template <typename Key, typename Value>
std::set<Key> Differences(const std::map<Key, Value>& a,
                          const std::map<Key, Value>& b) {
  std::set<Key> keys;
  for (const auto& [key, value] : a) {
    const auto it = b.find(key);
    if (it == b.end() || it->second != value) {
      keys.insert(key);
    }
  }
  for (const auto& [key, value] : b) {
    if (!a.contains(key)) {
      keys.insert(key);
    }
  }
  return keys;
}

// Lives on the UI thread, forever.
class EraReloader {
 public:
  EraReloader()
      : background_(base::ThreadPool::CreateSequencedTaskRunner(
            {base::MayBlock(), base::TaskPriority::USER_VISIBLE,
             base::TaskShutdownBehavior::SKIP_ON_SHUTDOWN})),
        watcher_(background_,
                 ErasFolder(),
                 base::BindPostTaskToCurrentDefault(
                     base::BindRepeating(&EraReloader::OnFilesChanged,
                                         base::Unretained(this)))),
        translations_watcher_(
            background_,
            TranslationsFolder(),
            base::BindPostTaskToCurrentDefault(
                base::BindRepeating(&EraReloader::OnFilesChanged,
                                    base::Unretained(this)))) {
    // chrome://flags.
    SetLookChangedCallback(base::BindRepeating(&EraReloader::OnFilesChanged,
                                               base::Unretained(this)));
  }

 private:
  void OnFilesChanged() {
    second_chance_used_ = false;
    timer_.Start(FROM_HERE, kQuietTime, this, &EraReloader::Read);
  }

  void Read() {
    background_->PostTaskAndReplyWithResult(
        FROM_HERE, base::BindOnce(&LoadEraWithPictures),
        base::BindOnce(&EraReloader::Apply, base::Unretained(this)));
  }

  void Apply(std::unique_ptr<EraData> era) {
    if (timer_.IsRunning()) {
      return;  // Something changed again in the meantime.
    }
    if (!era->problems.empty()) {
      if (!std::exchange(second_chance_used_, true)) {
        timer_.Start(FROM_HERE, kSecondChance, this, &EraReloader::Read);
        return;
      }
      // Keep looking like before. The message has a thread of its own, so the
      // browser keeps working behind it.
      if (era->problems != shown_problems_) {
        shown_problems_ = era->problems;
        base::ThreadPool::CreateSequencedTaskRunner(
            {base::MayBlock(),
             base::TaskShutdownBehavior::CONTINUE_ON_SHUTDOWN})
            ->PostTask(FROM_HERE,
                       base::BindOnce(&ShowEraProblems, shown_problems_));
      }
      return;
    }
    shown_problems_.clear();

    const EraData& old = CurrentEra();
    const bool brand_changed =
        old.brand != era->brand || old.own_brand != era->own_brand;
    const bool frame_changed = old.frame != era->frame;
    const bool look_changed =
        brand_changed || frame_changed || old.avatar != era->avatar ||
        old.menus != era->menus || old.zoom != era->zoom ||
        old.numbers != era->numbers || old.texts != era->texts ||
        old.picture_files != era->picture_files ||
        old.pictures != era->pictures;
    std::set<std::string> pages =
        Differences(old.page_versions, era->page_versions);
    bool error_pages_changed = std::ranges::any_of(
        kErrorPages, [&](const char* name) { return pages.contains(name); });
    // Not a page with an address, and open pages don't need a reload for it.
    const bool player_changed = pages.erase(kPlayerPage) > 0;
    pages.erase(kControlsPage);
    if (old.built_in != era->built_in) {
      error_pages_changed = true;
      // The incognito page isn't a file, but every built-in era has its own.
      pages.insert(chrome::kChromeUINewTabHost);
    }

    if (brand_changed || old.page_texts != era->page_texts) {
      error_pages_changed = true;
      pages.insert(chrome::kChromeUINewTabHost);
      for (const auto& [host, folder] : era->pages) {
        pages.insert(host);
      }
    }

    if (pages.contains(chrome::kChromeUIClassicNtpHost) ||
        pages.contains(kIncognitoPage)) {
      // That's the address its files have, not the one of the tab.
      pages.insert(chrome::kChromeUINewTabHost);
    }

    if (error_pages_changed) {
      // Shows them all: chrome://interstitials.
      pages.insert(chrome::kChromeUIInterstitialHost);
    }

    UseEra(std::move(era));

    if (look_changed || player_changed) {
      UpdateClassicPlayers();
    }
    // Does nothing if they are the same. #classic-controls isn't in the era.
    UpdateClassicControls();
    if (look_changed) {
      UpdateDarkMode();
      if (frame_changed) {
        ChangeFrames();
      }
      RefreshWindows();
      RenameWindows();
    }
    if (!pages.empty()) {
      UpdateClassicPages();
      ReloadPages(pages);
    }
    if (error_pages_changed) {
      ReloadErrorPages();
    }
  }

  const scoped_refptr<base::SequencedTaskRunner> background_;
  base::OneShotTimer timer_;
  bool second_chance_used_ = false;
  std::vector<std::string> shown_problems_;
  base::SequenceBound<FolderWatcher> watcher_;
  base::SequenceBound<FolderWatcher> translations_watcher_;
};

}  // namespace

void StartEraReloader() {
  static base::NoDestructor<EraReloader> reloader;
}

}  // namespace classic
