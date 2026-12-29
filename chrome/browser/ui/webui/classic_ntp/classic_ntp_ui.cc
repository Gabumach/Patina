// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/classic_ntp/classic_ntp_ui.h"

#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/i18n/rtl.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "chrome/browser/history/top_sites_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/tab_restore_service_factory.h"
#include "chrome/browser/themes/theme_service.h"
#include "chrome/browser/themes/theme_service_factory.h"
#include "chrome/browser/themes/theme_service_observer.h"
#include "chrome/browser/ui/browser_live_tab_context.h"
#include "chrome/browser/ui/webui/classic_ntp/classic_thumbnails.h"
#include "chrome/browser/ui/webui/favicon_source.h"
#include "chrome/browser/ui/webui/theme_source.h"
#include "chrome/grit/browser_resources.h"
#include "components/bookmarks/common/bookmark_pref_names.h"
#include "components/favicon_base/favicon_url_parser.h"
#include "components/grit/components_scaled_resources.h"
#include "components/history/core/browser/history_types.h"
#include "components/history/core/browser/top_sites.h"
#include "components/history/core/browser/top_sites_observer.h"
#include "components/prefs/pref_change_registrar.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"
#include "components/sessions/core/serialized_navigation_entry.h"
#include "components/sessions/core/session_id.h"
#include "components/sessions/core/tab_restore_service.h"
#include "components/sessions/core/tab_restore_service_observer.h"
#include "components/sessions/core/tab_restore_types.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/url_data_source.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "content/public/browser/web_ui_message_handler.h"
#include "services/network/public/mojom/content_security_policy.mojom.h"
#include "ui/base/webui/resource_path.h"
#include "ui/base/window_open_disposition.h"
#include "ui/classic/brand.h"
#include "ui/classic/era_files.h"
#include "ui/classic/translations.h"
#include "url/gurl.h"

namespace {

// Chrome 5: the bits of `shown_sections` (dom_ui/shown_sections_handler.h).
// The page has the same list, called Section, in new_new_tab.html.
constexpr int kThumb = 1;
constexpr int kRecent = 4;
constexpr int kTips = 8;

// Chrome 5: `max_count` in RecentlyClosedTabsHandler::TabRestoreServiceChanged.
constexpr size_t kMaxRecentlyClosed = 10;

// Chrome 5: kMostVisitedPages. The page has eight boxes.
constexpr int kMostVisitedPages = 8;

// Chrome 5: prefs::kNTPMostVisitedPinnedURLs. The sites you pinned, saved in
// the profile as {"https://site/": {"title": "Site", "index": 2}, ...}.
constexpr char kPinnedUrlsPref[] = "classic_ntp.pinned_urls";

// Sites the user put on the Apps page: a list of {id, title, url, icon, type}.
// Only the page knows what's in it.
constexpr char kAppSitesPref[] = "classic_ntp.app_sites";

// Closed new tab pages aren't worth listing. Chrome 5 had one address for its
// new tab page; 156 has a few, and ours on top.
bool IsNewTabPage(const GURL& url) {
  return url.SchemeIs(content::kChromeUIScheme) &&
         (url.host() == chrome::kChromeUIClassicNtpHost ||
          url.host() == classic::kClassicAppsHost || url.host() == "newtab" ||
          url.host() == "new-tab-page" ||
          url.host() == "new-tab-page-third-party");
}

// Chrome 5: NewTabUI::SetURLTitleAndDirection. Puts in what the page needs to
// draw a link. Most visited will use this too.
void SetUrlTitleAndDirection(base::DictValue& value,
                             const std::u16string& title,
                             const GURL& url) {
  value.Set("url", url.spec());
  // A page without a title shows its address instead.
  value.Set("title", title.empty() ? base::UTF8ToUTF16(url.spec()) : title);
  value.Set("direction", base::i18n::GetFirstStrongCharacterDirection(title) ==
                                 base::i18n::RIGHT_TO_LEFT
                             ? "rtl"
                             : "ltr");
}

// Chrome 5: RecentlyClosedTabsHandler::TabToValue. One closed tab as the page
// wants it, or nothing if it shouldn't be listed.
std::optional<base::DictValue> TabToValue(
    const sessions::tab_restore::Tab& tab) {
  if (tab.navigations.empty()) {
    return std::nullopt;
  }
  // A tab remembers every page of its back/forward list; this is the one it was
  // showing when it closed.
  const sessions::SerializedNavigationEntry& page =
      tab.navigations.at(tab.normalized_navigation_index());
  if (IsNewTabPage(page.virtual_url())) {
    return std::nullopt;
  }
  base::DictValue value;
  value.Set("type", "tab");
  SetUrlTitleAndDirection(value, page.title(), page.virtual_url());
  return value;
}

// Chrome 5: RecentlyClosedTabsHandler::WindowToValue. A closed window is a list
// of its tabs; the page shows "3 Tabs" and lists them under the mouse.
std::optional<base::DictValue> WindowToValue(
    const sessions::tab_restore::Window& window) {
  base::ListValue tabs;
  for (const auto& tab : window.tabs) {
    if (std::optional<base::DictValue> value = TabToValue(*tab)) {
      tabs.Append(std::move(*value));
    }
  }
  if (tabs.empty()) {
    return std::nullopt;
  }
  base::DictValue value;
  value.Set("type", "window");
  value.Set("tabs", std::move(tabs));
  return value;
}

////////////////////////////////////////////////////////////////////////////////
// Answers the page's chrome.send() messages.
//
// The page calls   chrome.send('getMostVisited')
// we answer with   CallJavascriptFunction("mostVisitedPages", ...)
// which runs the page's own function of that name in new_new_tab.js.
////////////////////////////////////////////////////////////////////////////////
class ClassicNtpHandler : public content::WebUIMessageHandler,
                          public sessions::TabRestoreServiceObserver,
                          public history::TopSitesObserver,
                          public ThemeServiceObserver {
 public:
  ClassicNtpHandler() = default;
  ClassicNtpHandler(const ClassicNtpHandler&) = delete;
  ClassicNtpHandler& operator=(const ClassicNtpHandler&) = delete;
  ~ClassicNtpHandler() override = default;

  void RegisterMessages() override {
    web_ui()->RegisterMessageCallback(
        "getMostVisited",
        base::BindRepeating(&ClassicNtpHandler::HandleGetMostVisited,
                            base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "blacklistURLFromMostVisited",
        base::BindRepeating(&ClassicNtpHandler::HandleBlockUrl,
                            base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "removeURLsFromMostVisitedBlacklist",
        base::BindRepeating(&ClassicNtpHandler::HandleUnblockUrls,
                            base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "clearMostVisitedURLsBlacklist",
        base::BindRepeating(&ClassicNtpHandler::HandleClearBlockedUrls,
                            base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "addPinnedURL",
        base::BindRepeating(&ClassicNtpHandler::HandleAddPinnedUrl,
                            base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "removePinnedURL",
        base::BindRepeating(&ClassicNtpHandler::HandleRemovePinnedUrl,
                            base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "getRecentlyClosedTabs",
        base::BindRepeating(&ClassicNtpHandler::HandleGetRecentlyClosedTabs,
                            base::Unretained(this)));

    web_ui()->RegisterMessageCallback(
        "reopenTab", base::BindRepeating(&ClassicNtpHandler::HandleReopenTab,
                                         base::Unretained(this)));

    web_ui()->RegisterMessageCallback(
        "getAppSites",
        base::BindRepeating(&ClassicNtpHandler::HandleGetAppSites,
                            base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "setAppSites",
        base::BindRepeating(&ClassicNtpHandler::HandleSetAppSites,
                            base::Unretained(this)));

    // The theme's picture starts lower while the bookmark bar floats over it.
    Profile* const profile = Profile::FromWebUI(web_ui());
    theme_observation_.Observe(ThemeServiceFactory::GetForProfile(profile));
    bookmark_bar_pref_.Init(profile->GetPrefs());
    bookmark_bar_pref_.Add(
        bookmarks::prefs::kShowBookmarkBar,
        base::BindRepeating(&ClassicNtpHandler::OnThemeChanged,
                            base::Unretained(this)));
    bookmark_bar_pref_.Add(kAppSitesPref,
                           base::BindRepeating(&ClassicNtpHandler::SendAppSites,
                                               base::Unretained(this)));

    // Everything else the page can send. 156 treats a message nobody
    // registered as a bug, so these do nothing for now. To make one work, take
    // it out of this list and give it a function like the ones above.
    for (std::string_view message :
         {"logEventTime", "getTips", "GetSyncMessage", "SyncLinkClicked",
          "stopPromoLineMessage", "setHomePage", "getShownSections",
          "setShownSections"}) {
      web_ui()->RegisterMessageCallback(message, base::DoNothing());
    }
  }

  // Runs when the page goes away or reloads: nobody to tell about changes.
  void OnJavascriptDisallowed() override {
    observation_.Reset();
    top_sites_observation_.Reset();
    weak_factory_.InvalidateWeakPtrs();  // Drops answers still on their way.
  }

  // ThemeServiceObserver:
  // The page loads chrome://theme/css/classic_theme.css again. A page of your
  // own can do without this function.
  void OnThemeChanged() override {
    web_ui()->GetWebContents()->GetPrimaryMainFrame()->ExecuteJavaScript(
        u"if (window.themeChanged) themeChanged();", base::NullCallback());
  }

  // sessions::TabRestoreServiceObserver:
  // Chrome 5 had this same function doing this same job. It runs whenever a tab
  // closes or is reopened, and when last session's tabs are loaded, so the bar
  // stays right while the page is open.
  void TabRestoreServiceChanged(sessions::TabRestoreService* service) override {
    base::ListValue list;
    std::set<std::string> seen;  // Title + address of what's listed.

    for (const auto& entry : service->entries()) {  // Newest first.
      if (list.size() == kMaxRecentlyClosed) {
        break;
      }

      std::optional<base::DictValue> value;
      if (entry->type == sessions::tab_restore::TAB) {
        value =
            TabToValue(static_cast<const sessions::tab_restore::Tab&>(*entry));
        // Chrome 5: EnsureTabIsUnique. The same page closed twice shows once.
        if (value && !seen.insert(*value->FindString("title") +
                                  *value->FindString("url"))
                          .second) {
          continue;
        }
      } else if (entry->type == sessions::tab_restore::WINDOW) {
        value = WindowToValue(
            static_cast<const sessions::tab_restore::Window&>(*entry));
      }
      // 156 also has GROUP and SPLIT entries. Chrome 5 had no tab groups or
      // split view, so its page can't show them: they're left out.

      if (value) {
        // The page gives this number back in reopenTab.
        value->Set("sessionId", entry->id.id());
        list.Append(std::move(*value));
      }
    }

    // Runs the page's own recentlyClosedTabs(list) in new_new_tab.js.
    CallJavascriptFunction("recentlyClosedTabs", list);
  }

  void TabRestoreServiceLoaded(sessions::TabRestoreService* service) override {
    TabRestoreServiceChanged(service);
  }

  void TabRestoreServiceDestroyed(
      sessions::TabRestoreService* service) override {
    observation_.Reset();
  }

  // history::TopSitesObserver:
  void TopSitesLoaded(history::TopSites* top_sites) override {}

  // The list changed while the page is open, for example because you cleared
  // your history. BLOCKED_URLS means you removed a site here: the page asks for
  // the new list by itself then, so we don't send it twice.
  void TopSitesChanged(history::TopSites* top_sites,
                       ChangeReason change_reason) override {
    if (change_reason == ChangeReason::MOST_VISITED) {
      AskForMostVisited();
    }
  }

 private:
  PrefService* GetPrefs() { return Profile::FromWebUI(web_ui())->GetPrefs(); }

  scoped_refptr<history::TopSites> GetTopSites() {
    return TopSitesFactory::GetForProfile(Profile::FromWebUI(web_ui()));
  }

  sessions::TabRestoreService* GetTabRestoreService() {
    return TabRestoreServiceFactory::GetForProfile(
        Profile::FromWebUI(web_ui()));
  }

  // Most visited, step 1: the page asks, when it opens and after you remove a
  // site or undo that.
  void HandleGetMostVisited(const base::ListValue& args) {
    AllowJavascript();  // Has to be called before the first answer.
    scoped_refptr<history::TopSites> top_sites = GetTopSites();
    if (top_sites && !top_sites_observation_.IsObserving()) {
      top_sites_observation_.Observe(top_sites.get());
      // TopSites keeps a ready list and only updates it now and then. This has
      // it look at your history now; if anything's different, TopSitesChanged
      // above runs a moment later.
      top_sites->SyncWithHistory();
    }
    AskForMostVisited();
  }

  // Step 2, Chrome 5: StartQueryForMostVisited. We don't get the list back from
  // this call. We hand over a function to run once the list is there, which may
  // be right away or, just after startup, a bit later. If you've closed the tab
  // by then, the weak pointer makes sure nothing runs.
  void AskForMostVisited() {
    scoped_refptr<history::TopSites> top_sites = GetTopSites();
    if (!top_sites) {  // Incognito windows have none.
      OnMostVisitedAvailable({});
      return;
    }
    top_sites->GetMostVisitedURLs(
        base::BindOnce(&ClassicNtpHandler::OnMostVisitedAvailable,
                       weak_factory_.GetWeakPtr()));
  }

  // Step 3, Chrome 5: OnSegmentUsageAvailable. Fills the eight boxes in order.
  // A pinned site gets its own box; the others get the next site from the list.
  // Sites you removed aren't in `sites`: TopSites leaves them out itself.
  void OnMostVisitedAvailable(const history::MostVisitedURLList& sites) {
    const base::DictValue& pinned_urls = GetPrefs()->GetDict(kPinnedUrlsPref);
    base::ListValue pages;
    size_t next_site = 0;

    for (int box = 0; box < kMostVisitedPages; ++box) {
      base::DictValue page;

      // Is something pinned to this box? (Chrome 5: GetPinnedURLAtIndex.)
      for (const auto [url, value] : pinned_urls) {
        const base::DictValue* pin = value.GetIfDict();
        if (pin && pin->FindInt("index") == box) {
          const std::string* title = pin->FindString("title");
          SetUrlTitleAndDirection(
              page, title ? base::UTF8ToUTF16(*title) : std::u16string(),
              GURL(url));
          page.Set("pinned", true);
          break;
        }
      }

      // If not, the next site that isn't pinned somewhere else.
      while (page.empty() && next_site < sites.size()) {
        const history::MostVisitedURL& site = sites[next_site++];
        if (!pinned_urls.contains(site.url.spec())) {
          SetUrlTitleAndDirection(page, site.title, site.url);
          page.Set("pinned", false);
        }
      }

      // The page gets the site's picture itself, from chrome://thumb/<address>:
      // see classic_thumbnails.h.
      if (page.empty()) {
        page.Set("filler", true);  // Nothing left: an empty box.
      }
      pages.Append(std::move(page));
    }

    // Runs the page's own mostVisitedPages(data, firstRun) in new_new_tab.js.
    // Chrome 5 said `true` once, to show a welcome message. We never do.
    CallJavascriptFunction("mostVisitedPages", pages, base::Value(false));
  }

  // The X on a box. Chrome 5 called this list the blacklist and kept it itself;
  // in 156 it belongs to TopSites.
  void HandleBlockUrl(const base::ListValue& args) {
    if (args.empty() || !args[0].is_string()) {
      return;
    }
    const GURL url(args[0].GetString());
    RemovePinnedUrl(url);  // Or it would stay in its box.
    if (scoped_refptr<history::TopSites> top_sites = GetTopSites()) {
      top_sites->AddBlockedUrl(url);
    }
    // No answer needed: the page sends getMostVisited next.
  }

  // "Undo" after the X.
  void HandleUnblockUrls(const base::ListValue& args) {
    scoped_refptr<history::TopSites> top_sites = GetTopSites();
    if (!top_sites) {
      return;
    }
    for (const base::Value& url : args) {
      if (url.is_string()) {
        top_sites->RemoveBlockedUrl(GURL(url.GetString()));
      }
    }
    top_sites->SyncWithHistory();  // See HandleClearBlockedUrls.
  }

  // "Restore all removed thumbnails" in the page's menu.
  void HandleClearBlockedUrls(const base::ListValue& args) {
    if (scoped_refptr<history::TopSites> top_sites = GetTopSites()) {
      top_sites->ClearBlockedUrls();
      // TopSites may have dropped the removed sites from its list by now, so it
      // has to find them in your history again. TopSitesChanged tells the page.
      top_sites->SyncWithHistory();
    }
  }

  // The pin on a box, and dragging a box, which pins it where you drop it:
  // chrome.send('addPinnedURL', [url, title, icon, picture, '2']).
  void HandleAddPinnedUrl(const base::ListValue& args) {
    int index = 0;
    if (args.size() != 5 || !args[0].is_string() || !args[1].is_string() ||
        !args[4].is_string() ||
        !base::StringToInt(args[4].GetString(), &index) || index < 0 ||
        index >= kMostVisitedPages) {
      return;
    }
    const GURL url(args[0].GetString());
    if (!url.is_valid()) {
      return;
    }

    // Writes to the setting; it's saved when `pinned_urls` goes out of scope.
    ScopedDictPrefUpdate pinned_urls(GetPrefs(), kPinnedUrlsPref);
    // One site per box: whatever was pinned there makes way.
    for (const auto [old_url, value] : *pinned_urls) {
      if (value.is_dict() && value.GetDict().FindInt("index") == index) {
        pinned_urls->Remove(old_url);
        break;  // The list just changed, so the loop can't go on. One at most.
      }
    }
    base::DictValue pin;
    pin.Set("title", args[1].GetString());
    pin.Set("index", index);
    pinned_urls->Set(url.spec(), std::move(pin));
  }

  void HandleRemovePinnedUrl(const base::ListValue& args) {
    if (!args.empty() && args[0].is_string()) {
      RemovePinnedUrl(GURL(args[0].GetString()));
    }
  }

  void RemovePinnedUrl(const GURL& url) {
    ScopedDictPrefUpdate(GetPrefs(), kPinnedUrlsPref)->Remove(url.spec());
  }

  void HandleGetAppSites(const base::ListValue& args) {
    AllowJavascript();
    SendAppSites();
  }
  // Also to other open pages, when one changes the list.
  void SendAppSites() {
    if (IsJavascriptAllowed()) {
      CallJavascriptFunction("appSites", GetPrefs()->GetList(kAppSitesPref));
    }
  }
  void HandleSetAppSites(const base::ListValue& args) {
    if (args.size() != 1 || !args[0].is_list()) {
      return;
    }
    base::ListValue sites;
    for (const base::Value& site : args[0].GetList()) {
      const std::string* const url =
          site.is_dict() ? site.GetDict().FindString("url") : nullptr;
      if (url && GURL(*url).is_valid()) {
        sites.Append(site.Clone());
      }
    }
    GetPrefs()->SetList(kAppSitesPref, std::move(sites));
  }

  // The page asks for the list once, when it opens.
  void HandleGetRecentlyClosedTabs(const base::ListValue& args) {
    AllowJavascript();
    sessions::TabRestoreService* service = GetTabRestoreService();
    if (!service) {  // Incognito and guest windows have none.
      CallJavascriptFunction("recentlyClosedTabs", base::ListValue());
      return;
    }
    if (!observation_.IsObserving()) {
      observation_.Observe(service);  // Chrome 5: AddObserver(this).
      // Does nothing if they're loaded already. 156 loads them a moment later
      // and then calls TabRestoreServiceLoaded above.
      service->LoadTabsFromLastSession();
    }
    TabRestoreServiceChanged(service);
  }

  // A click in the bar: chrome.send('reopenTab', ['123']).
  void HandleReopenTab(const base::ListValue& args) {
    // Chrome 5's page sends the number as text.
    int id = 0;
    if (args.empty() || !args[0].is_string() ||
        !base::StringToInt(args[0].GetString(), &id)) {
      return;
    }
    sessions::TabRestoreService* service = GetTabRestoreService();
    if (!service) {
      return;
    }
    // CURRENT_TAB: a tab comes back in place of this new tab page, as in Chrome
    // 5 (its last argument there, `true`). That closes this page, and this
    // object with it, so nothing may come after this line.
    service->RestoreEntryById(BrowserLiveTabContext::FindContextForWebContents(
                                  web_ui()->GetWebContents()),
                              SessionID::FromSerializedValue(id),
                              WindowOpenDisposition::CURRENT_TAB);
  }

  // Signs us up for changes, and off again when this object goes.
  base::ScopedObservation<sessions::TabRestoreService,
                          sessions::TabRestoreServiceObserver>
      observation_{this};
  base::ScopedObservation<history::TopSites, history::TopSitesObserver>
      top_sites_observation_{this};
  base::ScopedObservation<ThemeService, ThemeServiceObserver>
      theme_observation_{this};
  PrefChangeRegistrar bookmark_bar_pref_;

  // Makes the weak pointers for AskForMostVisited. Has to stay last.
  base::WeakPtrFactory<ClassicNtpHandler> weak_factory_{this};
};

// The page's pictures: chrome://classic-ntp/images/... in its CSS. To add one,
// put it in resources/classic_ntp/images, name it in browser_resources.grd and
// add it here.
void AddPictures(content::WebUIDataSource* source) {
  static constexpr webui::ResourcePath kPictures[] = {
      {"images/checkbox_black.png", IDR_CLASSIC_NTP_IMAGES_CHECKBOX_BLACK_PNG},
      {"images/checkbox_white.png", IDR_CLASSIC_NTP_IMAGES_CHECKBOX_WHITE_PNG},
      {"images/close_bar.png", IDR_CLASSIC_NTP_IMAGES_CLOSE_BAR_PNG},
      {"images/close_bar_h.png", IDR_CLASSIC_NTP_IMAGES_CLOSE_BAR_H_PNG},
      {"images/close_bar_p.png", IDR_CLASSIC_NTP_IMAGES_CLOSE_BAR_P_PNG},
      {"images/closed_window.png", IDR_CLASSIC_NTP_IMAGES_CLOSED_WINDOW_PNG},
      {"images/ntp_close.png", IDR_CLASSIC_NTP_IMAGES_NTP_CLOSE_PNG},
      {"images/ntp_close_h.png", IDR_CLASSIC_NTP_IMAGES_NTP_CLOSE_H_PNG},
      {"images/ntp_close_p.png", IDR_CLASSIC_NTP_IMAGES_NTP_CLOSE_P_PNG},
      {"images/ntp_extensions_promo.png",
       IDR_CLASSIC_NTP_IMAGES_NTP_EXTENSIONS_PROMO_PNG},
      {"images/ntp_list_off.png", IDR_CLASSIC_NTP_IMAGES_NTP_LIST_OFF_PNG},
      {"images/ntp_list_off_h.png", IDR_CLASSIC_NTP_IMAGES_NTP_LIST_OFF_H_PNG},
      {"images/ntp_list_off_p.png", IDR_CLASSIC_NTP_IMAGES_NTP_LIST_OFF_P_PNG},
      {"images/ntp_list_on.png", IDR_CLASSIC_NTP_IMAGES_NTP_LIST_ON_PNG},
      {"images/ntp_list_on_h.png", IDR_CLASSIC_NTP_IMAGES_NTP_LIST_ON_H_PNG},
      {"images/ntp_list_on_p.png", IDR_CLASSIC_NTP_IMAGES_NTP_LIST_ON_P_PNG},
      {"images/ntp_menu_mask.png", IDR_CLASSIC_NTP_IMAGES_NTP_MENU_MASK_PNG},
      {"images/ntp_option.png", IDR_CLASSIC_NTP_IMAGES_NTP_OPTION_PNG},
      {"images/ntp_option_h.png", IDR_CLASSIC_NTP_IMAGES_NTP_OPTION_H_PNG},
      {"images/ntp_option_p.png", IDR_CLASSIC_NTP_IMAGES_NTP_OPTION_P_PNG},
      {"images/ntp_pin_off.png", IDR_CLASSIC_NTP_IMAGES_NTP_PIN_OFF_PNG},
      {"images/ntp_pin_off_h.png", IDR_CLASSIC_NTP_IMAGES_NTP_PIN_OFF_H_PNG},
      {"images/ntp_pin_off_p.png", IDR_CLASSIC_NTP_IMAGES_NTP_PIN_OFF_P_PNG},
      {"images/ntp_pin_on.png", IDR_CLASSIC_NTP_IMAGES_NTP_PIN_ON_PNG},
      {"images/ntp_pin_on_h.png", IDR_CLASSIC_NTP_IMAGES_NTP_PIN_ON_H_PNG},
      {"images/ntp_pin_on_p.png", IDR_CLASSIC_NTP_IMAGES_NTP_PIN_ON_P_PNG},
      {"images/ntp_thumb_off.png", IDR_CLASSIC_NTP_IMAGES_NTP_THUMB_OFF_PNG},
      {"images/ntp_thumb_off_h.png",
       IDR_CLASSIC_NTP_IMAGES_NTP_THUMB_OFF_H_PNG},
      {"images/ntp_thumb_off_p.png",
       IDR_CLASSIC_NTP_IMAGES_NTP_THUMB_OFF_P_PNG},
      {"images/ntp_thumb_on.png", IDR_CLASSIC_NTP_IMAGES_NTP_THUMB_ON_PNG},
      {"images/ntp_thumb_on_h.png", IDR_CLASSIC_NTP_IMAGES_NTP_THUMB_ON_H_PNG},
      {"images/ntp_thumb_on_p.png", IDR_CLASSIC_NTP_IMAGES_NTP_THUMB_ON_P_PNG},
      {"images/product_logo.png", IDR_PRODUCT_LOGO},
  };
  source->AddResourcePaths(kPictures);
}

// The page's texts. The left names are the ones in new_new_tab.html
// (i18n-content="...") and new_new_tab.js (localStrings.getString('...')); the
// English is Chrome 5's, from its generated_resources.grd.
void AddStrings(content::WebUIDataSource* source) {
  static constexpr struct {
    std::string_view name;
    std::u16string_view text;
  } kStrings[] = {
      {"title", u"New Tab"},
      {"mostvisited", u"Most visited"},
      {"restorethumbnails", u"Restore all removed thumbnails"},
      {"recentlyclosed", u"Recently closed"},
      {"closedwindowsingle", u"1 Tab"},
      // The page puts the number of tabs where $1 is.
      {"closedwindowmultiple", u"$1 Tabs"},
      {"attributionintro", u"Theme created by"},
      {"viewfullhistory", u"View full history"},
      {"thumbnailremovednotification", u"Thumbnail removed."},
      {"undothumbnailremove", u"Undo"},
      {"removethumbnailtooltip", u"Don't show on this page"},
      {"pinthumbnailtooltip", u"Keep on this page"},
      {"unpinthumbnailtooltip", u"Don't keep on this page"},
      {"showhidethumbnailtooltip", u"Thumbnail view"},
      {"showhidelisttooltip", u"List view"},
      {"pagedisplaytooltip", u"Change page layout"},
      {"firstrunnotification",
       u"Over time, the area below will show your eight most visited sites."},
      {"closefirstrunnotification", u"Close"},
      {"tips", u"Tips"},
      {"tip0",
       u"Tip: Type a search into the address bar and press Enter to search the "
       u"web."},
      {"tip1",
       u"Tip: Drag a tab out of the window to open it in a new window."},
      {"tip2",
       u"Tip: Press <b>Ctrl+Shift+T</b> to reopen the last tab you closed."},
      {"tip3", u"Tip: Press <b>Ctrl+Shift+N</b> to open an incognito window."},
      {"tip4", u"Tip: Drag a link onto the tab strip to open it in a new tab."},
      {"tip5", u"Tip: Press <b>Ctrl+L</b> to jump to the address bar."},
      {"tip6", u"Tip: Press <b>Ctrl+D</b> to bookmark the current page."},
      {"close", u"Close"},
      {"promonew", u"New!"},
      {"promomessage",
       u"Google Chromium now has <a "
       u"href=\"https://chromewebstore.google.com/category/extensions\">"
       u"extensions</a> and <button>bookmark sync</button>."},
      {"extensionslink", u"chrome://extensions/"},
  };
  const classic::EraData* const era =
      &classic::EraForPage(classic::kClassicNtpPage);
  for (const auto& string : kStrings) {
    // "Google Chromium" becomes the name of the brand.
    source->AddString(
        string.name,
        classic::PutBrandInText(0, base::UTF8ToUTF16(classic::TranslatePageText(
                                       base::UTF16ToUTF8(string.text), era))));
  }

  // Not texts, but the page reads them the same way.
  source->AddString("textdirection", base::i18n::IsRTL() ? "rtl" : "ltr");
  source->AddString("fontfamily", "'Segoe UI', Arial, sans-serif");
  source->AddString("fontsize", "75%");
  source->AddString("anim", "true");
  source->AddString("bookmarkbarattached", "false");
  source->AddString("hasattribution", "false");
  source->AddString("syncispresent", "false");
  source->AddInteger("shown_sections", kThumb | kRecent | kTips);
}

}  // namespace

ClassicNtpUI::ClassicNtpUI(content::WebUI* web_ui)
    : ClassicNtpUI(web_ui, chrome::kChromeUIClassicNtpHost) {}

ClassicNtpUI::ClassicNtpUI(content::WebUI* web_ui, const std::string& host)
    : content::WebUIController(web_ui) {
  web_ui->AddMessageHandler(std::make_unique<ClassicNtpHandler>());

  // The page shows site icons as chrome://favicon/<address>, as Chrome 5 did.
  Profile* profile = Profile::FromWebUI(web_ui);
  content::URLDataSource::Add(
      profile, std::make_unique<FaviconSource>(
                   profile, chrome::FaviconUrlFormat::kFaviconLegacy));
  // The browser's theme: chrome://theme/css/classic_theme.css
  content::URLDataSource::Add(profile, std::make_unique<ThemeSource>(profile));
  // And their pictures as chrome://thumb/<address>.
  content::URLDataSource::Add(
      profile, std::make_unique<ClassicThumbnailSource>(profile));

  // The data source hands out the page's files: chrome://classic-ntp/<path>.
  content::WebUIDataSource* source =
      content::WebUIDataSource::CreateAndAdd(profile, host);
  source->SetDefaultResource(IDR_CLASSIC_NTP_HTML);
  source->AddResourcePath("new_new_tab.css", IDR_CLASSIC_NTP_CSS);
  source->AddResourcePath("newtab_theme_default.css",
                          IDR_CLASSIC_NTP_THEME_CSS);
  source->AddResourcePath("new_new_tab.js", IDR_CLASSIC_NTP_JS);
  source->AddResourcePath("i18n_template.js", IDR_CLASSIC_NTP_I18N_TEMPLATE_JS);
  source->AddResourcePath("local_strings.js", IDR_CLASSIC_NTP_LOCAL_STRINGS_JS);

  AddPictures(source);
  AddStrings(source);
  source->UseStringsJs();  // Serves them all as chrome://classic-ntp/strings.js

  // 156's pages may not have scripts inside the HTML or use innerHTML; Chrome
  // 5's page does both.
  source->DisableTrustedTypesCSP();
  source->OverrideContentSecurityPolicy(
      network::mojom::CSPDirectiveName::ScriptSrc,
      "script-src chrome://resources 'self' 'unsafe-inline';");
}

// static
void ClassicNtpUI::RegisterProfilePrefs(PrefRegistrySimple* registry) {
  registry->RegisterDictionaryPref(kPinnedUrlsPref);
  registry->RegisterListPref(kAppSitesPref);
}
