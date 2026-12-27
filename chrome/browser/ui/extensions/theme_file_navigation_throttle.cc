// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/extensions/theme_file_navigation_throttle.h"

#include <memory>
#include <optional>
#include <string>

#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/memory/weak_ptr.h"
#include "base/task/sequenced_task_runner.h"
#include "chrome/browser/extensions/extension_install_prompt.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/common/webui_url_constants.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/navigation_throttle_registry.h"
#include "content/public/browser/web_contents.h"
#include "extensions/browser/crx_installer.h"
#include "net/base/filename_util.h"
#include "ui/base/page_transition_types.h"
#include "url/gurl.h"
#include "url/origin.h"

namespace {

void InstallTheme(base::WeakPtr<content::WebContents> weak_contents,
                  const base::FilePath& path) {
  content::WebContents* contents = weak_contents.get();
  tabs::TabInterface* const tab =
      contents ? tabs::TabInterface::MaybeGetFromContents(contents) : nullptr;
  if (!tab) {
    return;
  }

  if (contents->GetController().IsInitialNavigation()) {
    // The tab was opened for the file, and would stay empty.
    TabStripModel* const tab_strip =
        tab->GetBrowserWindowInterface()->GetTabStripModel();
    if (tab_strip->count() > 1) {
      tab_strip->CloseWebContentsAt(tab_strip->GetIndexOfWebContents(contents),
                                    TabCloseTypes::CLOSE_NONE);
      contents = tab_strip->GetActiveWebContents();
      if (!contents) {
        return;
      }
    } else {
      contents->GetController().LoadURL(
          GURL(chrome::kChromeUINewTabURL), content::Referrer(),
          ui::PAGE_TRANSITION_AUTO_TOPLEVEL, std::string());
    }
  }

  scoped_refptr<extensions::CrxInstaller> installer =
      extensions::CrxInstaller::Create(
          contents->GetBrowserContext(),
          std::make_unique<ExtensionInstallPrompt>(
              contents, std::make_unique<extensions::InstallPromptData>(
                            extensions::InstallPromptData::UNSET_PROMPT_TYPE)));
  installer->set_error_on_unsupported_requirements(true);
  // Themes install right away, extensions show the install window first.
  installer->set_was_triggered_by_user_download();
  installer->set_off_store_install_allow_reason(
      extensions::CrxInstaller::OffStoreInstallAllowedBecausePref);
  installer->InstallCrx(path);
}

}  // namespace

// static
void ThemeFileNavigationThrottle::MaybeCreateAndAdd(
    content::NavigationThrottleRegistry& registry) {
  content::NavigationHandle& handle = registry.GetNavigationHandle();
  if (!handle.IsInPrimaryMainFrame() || !IsCrxFile(handle.GetURL()) ||
      Profile::FromBrowserContext(handle.GetWebContents()->GetBrowserContext())
          ->IsOffTheRecord()) {
    return;
  }
  // Not when a page on the disk opens the file by itself. A file that is
  // dropped on a page has an opaque origin and gets a new tab, see
  // DragController::PerformDrag(). A page has the first too, but not the
  // second: the popup blocker is in its way.
  const std::optional<url::Origin>& initiator = handle.GetInitiatorOrigin();
  const bool is_dropped =
      initiator && initiator->opaque() &&
      handle.GetWebContents()->GetController().IsInitialNavigation();
  if (handle.IsRendererInitiated() && !handle.HasUserGesture() && !is_dropped) {
    return;
  }
  registry.AddThrottle(std::make_unique<ThemeFileNavigationThrottle>(registry));
}

// static
bool ThemeFileNavigationThrottle::IsCrxFile(const GURL& url) {
  base::FilePath path;
  return url.SchemeIsFile() && net::FileURLToFilePath(url, &path) &&
         path.MatchesExtension(FILE_PATH_LITERAL(".crx"));
}

ThemeFileNavigationThrottle::ThemeFileNavigationThrottle(
    content::NavigationThrottleRegistry& registry)
    : content::NavigationThrottle(registry) {}

ThemeFileNavigationThrottle::~ThemeFileNavigationThrottle() = default;

content::NavigationThrottle::ThrottleCheckResult
ThemeFileNavigationThrottle::WillStartRequest() {
  base::FilePath path;
  if (!net::FileURLToFilePath(navigation_handle()->GetURL(), &path)) {
    return PROCEED;
  }
  // Later: a new tab isn't in the window yet, and it can't be closed here.
  base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE,
      base::BindOnce(&InstallTheme,
                     navigation_handle()->GetWebContents()->GetWeakPtr(),
                     path));
  return CANCEL_AND_IGNORE;
}

const char* ThemeFileNavigationThrottle::GetNameForLogging() {
  return "ThemeFileNavigationThrottle";
}
