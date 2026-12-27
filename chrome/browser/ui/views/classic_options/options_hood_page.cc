// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/json/values_util.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/download/download_prefs.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/bookmarks/bookmark_utils.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/select_file_policy/chrome_select_file_policy.h"
#include "chrome/browser/ui/simple_message_box.h"
#include "chrome/browser/ui/singleton_tabs.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/classic_options/options_controls.h"
#include "chrome/browser/ui/views/classic_options/options_pages.h"
#include "chrome/browser/ui/views/classic_options/options_settings.h"
#include "chrome/browser/ui/views/classic_options/options_window.h"
#include "chrome/browser/ui/webui/settings/settings_utils.h"
#include "chrome/browser/ui/zoom/chrome_zoom_level_prefs.h"
#include "chrome/common/pref_names.h"
#include "chrome/common/webui_url_constants.h"
#include "chrome/grit/branded_strings.h"
#include "chrome/grit/generated_resources.h"
#include "components/zoom/page_zoom.h"
#include "third_party/blink/public/common/page/page_zoom.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/simple_combobox_model.h"
#include "ui/color/color_id.h"
#include "ui/gfx/font_list.h"
#include "ui/shell_dialogs/select_file_dialog.h"
#include "ui/shell_dialogs/selected_file_info.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/controls/button/checkbox.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/combobox/combobox.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/link.h"
#include "ui/views/controls/scroll_view.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/layout/box_layout_view.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/widget/widget.h"
#include "url/gurl.h"

namespace classic_options {

namespace {

// From a picture of the real window.
constexpr gfx::Rect kListBounds(16, 15, 541, 444);
constexpr gfx::Rect kResetBounds(446, 467, 111, 26);
constexpr int kTitleX = 14;
constexpr int kTextX = 26;
constexpr int kControlX = 43;
constexpr int kRightMargin = 14;
constexpr int kRelated = 8;
constexpr int kUnrelated = 20;
// A checkbox has some room around it already.
constexpr int kCheckboxGap = 1;
constexpr int kButtonSpacing = 9;
constexpr char kWebServicesUrl[] =
    "https://support.google.com/chrome/answer/114836";

// The white list of Under the Hood. advanced_contents_view.cc in Chrome 5.
class HoodList : public views::BoxLayoutView,
                 public ui::SelectFileDialog::Listener {
  METADATA_HEADER(HoodList, views::BoxLayoutView)

 public:
  HoodList(Settings& settings, BrowserWindowInterface* browser)
      : settings_(settings), browser_(browser) {
    SetOrientation(views::BoxLayout::Orientation::kVertical);
    SetCrossAxisAlignment(views::BoxLayout::CrossAxisAlignment::kStretch);
    SetInsideBorderInsets(gfx::Insets::TLBR(13, 0, kUnrelated, kRightMargin));

    AddPrivacy();
    AddNetwork();
    AddTranslate();
    AddDownloads();
    AddWebContent();
    AddSecurity();
    // What Chrome 5 didn't have at all.
    AddSearch();
    AddTabs();
    AddPerformance();
    AddAccessibility();
    AddSystem();
  }
  ~HoodList() override {
    if (folder_dialog_) {
      folder_dialog_->ListenerDestroyed();
    }
  }

  void ResetAll() {
    for (const auto& [setting, value] : defaults_) {
      settings_->Reset(setting, value.Clone());
    }
    settings_->profile()->GetZoomLevelPrefs()->SetDefaultZoomLevelPref(0);
    DownloadPrefs::FromBrowserContext(settings_->profile())
        ->ResetAutoOpenByUser();
    settings_->UpdateSoon();
  }

 private:
  // ---- The sections

  void AddPrivacy() {
    AddSection(IDS_CLASSIC_OPTIONS_PRIVACY);
    AddPageButtons(
        kTextX, kRelated,
        {{IDS_CLASSIC_OPTIONS_CONTENT_SETTINGS,
          chrome::kContentSettingsSubPage},
         {IDS_CLASSIC_OPTIONS_CLEAR_DATA, chrome::kClearBrowserDataSubPage}});
    AddPageButtons(
        kTextX, kRelated,
        {{IDS_CLASSIC_OPTIONS_PRIVACY_GUIDE, chrome::kPrivacyGuideSubPage},
         {IDS_CLASSIC_OPTIONS_SAFETY_CHECK, chrome::kSafetyCheckSubPage},
         {IDS_CLASSIC_OPTIONS_COOKIES, chrome::kCookieSettingsSubPage}});
    AddText(IDS_CLASSIC_OPTIONS_WEB_SERVICES, kUnrelated);
    AddItem(CreateLink(IDS_CLASSIC_OPTIONS_LEARN_MORE,
                       base::BindRepeating(
                           [](BrowserWindowInterface* browser) {
                             ShowSingletonTab(browser, GURL(kWebServicesUrl));
                             CloseWindow();
                           },
                           base::Unretained(browser_))),
            kTextX, kRelated);
    AddCheck({"search.suggest_enabled", IDS_CLASSIC_OPTIONS_SUGGEST});
    AddCheck({"net.network_prediction_options", IDS_CLASSIC_OPTIONS_PREFETCH,
              /*on=*/0, /*off=*/2},
             base::Value(0));
    AddCheck({"net.network_prediction_options",
              IDS_SETTINGS_PRELOAD_PAGES_EXTENDED_PRELOADING_TITLE,
              /*on=*/3, /*off=*/0, /*gray_at=*/2},
             base::Value(), /*is_detail=*/true);
    AddCheck({"generated.safe_browsing", IDS_CLASSIC_OPTIONS_PHISHING,
              /*on=*/1, /*off=*/0},
             base::Value(1));
    AddCheck({"generated.safe_browsing", IDS_SETTINGS_SAFEBROWSING_ENHANCED,
              /*on=*/2, /*off=*/1, /*gray_at=*/0},
             base::Value(), /*is_detail=*/true);
    AddCheck({"url_keyed_anonymized_data_collection.enabled",
              IDS_SETTINGS_ENABLE_URL_KEYED_ANONYMIZED_DATA_COLLECTION});
    AddCheck({"enable_do_not_track", IDS_SETTINGS_ENABLE_DO_NOT_TRACK});
    AddCheck({"generated.third_party_cookie_blocking_setting",
              IDS_SETTINGS_THIRD_PARTY_COOKIES_PAGE_BLOCK_RADIO_LABEL,
              /*on=*/0, /*off=*/1},
             base::Value(1));
    AddCheck({"safety_hub.unused_site_permissions_revocation.enabled",
              IDS_SETTINGS_SAFETY_CHECK_UNUSED_SITE_PERMISSIONS_SETTING_LABEL});
    AddChoice(
        "generated.cookie_default_content_setting",
        IDS_CLASSIC_OPTIONS_SITE_DATA,
        MakeChoices(
            {{base::Value("allow"), IDS_CLASSIC_OPTIONS_SITE_DATA_ALLOW},
             {base::Value("session_only"),
              IDS_CLASSIC_OPTIONS_SITE_DATA_SESSION},
             {base::Value("block"), IDS_CLASSIC_OPTIONS_SITE_DATA_BLOCK}}),
        base::Value("allow"));
    AddChoice(
        "generated.notification", IDS_CLASSIC_OPTIONS_NOTIFICATIONS,
        MakeChoices(
            {{base::Value(0), IDS_SETTINGS_SITE_SETTINGS_PERMISSION_LOUD},
             {base::Value(1), IDS_SETTINGS_SITE_SETTINGS_PERMISSION_QUIET},
             {base::Value(2), IDS_SETTINGS_SITE_SETTINGS_PERMISSION_CPSS}}),
        base::Value(2));
  }

  void AddNetwork() {
    AddSection(IDS_CLASSIC_OPTIONS_NETWORK);
    AddText(IDS_CLASSIC_OPTIONS_PROXY_TEXT, kRelated);
    std::vector<std::unique_ptr<views::View>> row;
    row.push_back(
        CreateButton(IDS_CLASSIC_OPTIONS_PROXY, base::BindRepeating([] {
                       settings_utils::ShowNetworkProxySettings(nullptr);
                     })));
    row.push_back(CreatePageButton(IDS_CLASSIC_OPTIONS_SECURE_DNS, browser_,
                                   chrome::kSecuritySubPage));
    AddItem(CreateRow(std::move(row), kButtonSpacing), kControlX, kRelated);
  }

  void AddTranslate() {
    AddSection(IDS_CLASSIC_OPTIONS_TRANSLATE);
    AddCheck({"translate.enabled", IDS_CLASSIC_OPTIONS_TRANSLATE_OFFER});
    AddPageButtons(kControlX, kRelated,
                   {{IDS_CLASSIC_OPTIONS_TRANSLATE_LANGUAGES,
                     chrome::kLanguageOptionsSubPage}});
  }

  void AddDownloads() {
    AddSection(IDS_CLASSIC_OPTIONS_DOWNLOADS);
    AddText(IDS_CLASSIC_OPTIONS_DOWNLOADS_LOCATION, kRelated);

    // Chrome 5: FileDisplayArea, a field to look at only.
    auto place = std::make_unique<views::BoxLayoutView>();
    place->SetBorder(views::CreateSolidBorder(1, SkColorSetRGB(171, 173, 179)));
    place->SetInsideBorderInsets(gfx::Insets::TLBR(2, 3, 2, 3));
    place->SetBetweenChildSpacing(4);
    place->SetCrossAxisAlignment(views::BoxLayout::CrossAxisAlignment::kCenter);
    place->AddChildView(
        std::make_unique<views::ImageView>(chrome::GetBookmarkFolderIcon(
            chrome::BookmarkFolderIconType::kNormal, ui::kColorMenuIcon)));
    auto path = CreateText(std::u16string());
    path->SetMultiLine(false);
    path->SetElideBehavior(gfx::ELIDE_MIDDLE);
    path->SetEnabledColor(SkColorSetRGB(109, 109, 109));
    path_ = place->AddChildView(std::move(path));
    place->SetPreferredSize(gfx::Size(376, 22));

    browse_ = nullptr;
    std::vector<std::unique_ptr<views::View>> row;
    row.push_back(std::move(place));
    auto browse = CreateButton(
        IDS_CLASSIC_OPTIONS_BROWSE,
        base::BindRepeating(&HoodList::Browse, base::Unretained(this)));
    browse->SetMinSize(gfx::Size(87, 26));
    browse_ = browse.get();
    row.push_back(std::move(browse));
    AddItem(CreateRow(std::move(row), kButtonSpacing), kTextX, kRelated);
    defaults_.emplace_back(prefs::kDownloadDefaultDirectory, base::Value());

    AddCheck({"download.prompt_for_download", IDS_CLASSIC_OPTIONS_ASK_WHERE});
    AddCheck({"download_bubble.partial_view_enabled",
              IDS_SETTINGS_DOWNLOADS_SHOW_WHEN_FINISHED});

    auto_open_text_ = AddText(IDS_CLASSIC_OPTIONS_AUTO_OPEN_TEXT, kUnrelated);
    auto auto_open = CreateButton(
        IDS_CLASSIC_OPTIONS_AUTO_OPEN,
        base::BindRepeating(
            [](Settings* settings) {
              DownloadPrefs::FromBrowserContext(settings->profile())
                  ->ResetAutoOpenByUser();
              settings->UpdateSoon();
            },
            base::Unretained(&*settings_)));
    auto_open_ = auto_open.get();
    // In a row of its own, or it would be as wide as the list.
    row.clear();
    row.push_back(std::move(auto_open));
    AddItem(CreateRow(std::move(row), 0), kControlX, kRelated);
    settings_->AddUpdate(base::BindRepeating(&HoodList::UpdateDownloads,
                                             base::Unretained(this)));
  }

  void AddWebContent() {
    AddSection(IDS_CLASSIC_OPTIONS_WEB_CONTENT);
    AddText(IDS_CLASSIC_OPTIONS_FONTS_TEXT, kRelated);
    AddPageButtons(
        kControlX, kRelated,
        {{IDS_CLASSIC_OPTIONS_FONTS, "fonts"},
         {IDS_CLASSIC_OPTIONS_LANGUAGES, chrome::kLanguageOptionsSubPage}});
    AddChoice("webkit.webprefs.default_font_size",
              IDS_CLASSIC_OPTIONS_FONT_SIZE,
              MakeChoices({{base::Value(9), IDS_SETTINGS_VERY_SMALL_FONT},
                           {base::Value(12), IDS_SETTINGS_SMALL_FONT},
                           {base::Value(16), IDS_SETTINGS_MEDIUM_FONT},
                           {base::Value(20), IDS_SETTINGS_LARGE_FONT},
                           {base::Value(24), IDS_SETTINGS_VERY_LARGE_FONT}}));
    AddZoom();
    AddCheck({"browser.enable_spellchecking",
              IDS_SETTINGS_LANGUAGES_OFFER_TO_ENABLE_SPELL_CHECK});
  }

  void AddSecurity() {
    AddSection(IDS_CLASSIC_OPTIONS_SECURITY);
    AddText(IDS_CLASSIC_OPTIONS_CERTIFICATES_TEXT, kRelated);
    std::vector<std::unique_ptr<views::View>> row;
    row.push_back(CreateButton(
        IDS_CLASSIC_OPTIONS_CERTIFICATES,
        base::BindRepeating(
            [](BrowserWindowInterface* browser) {
              ShowSingletonTab(browser, GURL("chrome://certificate-manager/"));
              CloseWindow();
            },
            base::Unretained(browser_))));
    row.push_back(CreatePageButton(IDS_CLASSIC_OPTIONS_MORE_SECURITY, browser_,
                                   chrome::kSecuritySubPage));
    AddItem(CreateRow(std::move(row), kButtonSpacing), kControlX, kRelated);
    AddCheck(
        {"generated.https_first_mode_enabled", IDS_SETTINGS_HTTPS_ONLY_MODE,
         /*on=*/3, /*off=*/0},
        base::Value(3));
    AddCheck({"generated.https_first_mode_enabled",
              IDS_SETTINGS_HTTPS_FIRST_MODE_ENABLED_STRICT_LABEL, /*on=*/2,
              /*off=*/3, /*gray_at=*/0},
             base::Value(), /*is_detail=*/true);
    AddCheck({"generated.password_leak_detection",
              IDS_SETTINGS_PASSWORDS_LEAK_DETECTION_LABEL},
             base::Value(true));
  }

  void AddSearch() {
    AddSection(IDS_CLASSIC_OPTIONS_SEARCH_SECTION);
    AddChoice(
        "omnibox.keyword_space_triggering_enabled", IDS_CLASSIC_OPTIONS_KEYWORD,
        MakeChoices(
            {{base::Value(true),
              IDS_SETTINGS_SEARCH_ENGINES_KEYBOARD_SHORTCUTS_SPACE_OR_TAB},
             {base::Value(false),
              IDS_SETTINGS_SEARCH_ENGINES_KEYBOARD_SHORTCUTS_TAB}}));
    AddCheck(
        {"omnibox_everywhere.enabled", IDS_SETTINGS_OMNIBOX_EVERYWHERE_TOGGLE});
    AddCheck({"omnibox_everywhere.show_shortcuts",
              IDS_SETTINGS_OMNIBOX_EVERYWHERE_SHOW_SHORTCUTS_TITLE,
              /*on=*/2, /*off=*/1});
    AddPageButtons(
        kControlX, kRelated,
        {{IDS_CLASSIC_OPTIONS_SEARCH_SHORTCUT, chrome::kSearchSubPage}});
  }

  void AddTabs() {
    AddSection(IDS_CLASSIC_OPTIONS_TABS);
    AddCheck(
        {"bookmark_bar.show_on_all_tabs", IDS_SETTINGS_SHOW_BOOKMARKS_BAR});
    AddCheck({"bookmark_bar.show_tab_groups",
              IDS_SETTINGS_SHOW_TAB_GROUPS_IN_BOOKMARKS_BAR});
    AddCheck({"auto_pin_new_tab_groups", IDS_SETTINGS_AUTO_PIN_NEW_TAB_GROUPS});
    AddCheck(
        {"tab_search.pinned_to_tabstrip", IDS_SETTINGS_SHOW_TAB_SEARCH_BUTTON});
    AddCheck({"browser.ctrl_tab_mru", IDS_SETTINGS_CTRL_TAB_MRU});
    AddCheck({"browser.hovercard.image_previews_enabled",
              IDS_SETTINGS_SHOW_HOVER_CARD_IMAGES});
    AddCheck({"browser.hovercard.memory_usage_enabled",
              IDS_SETTINGS_SHOW_HOVER_CARD_MEMORY_USAGE});
    AddCheck({"browser.split_view_drag_and_drop_enabled",
              IDS_SETTINGS_ALLOW_SPLIT_VIEW_DRAG_AND_DROP_HORIZONTAL});
    AddChoice(
        "vertical_tabs.enabled", IDS_CLASSIC_OPTIONS_TAB_POSITION,
        MakeChoices({{base::Value(false), IDS_CLASSIC_OPTIONS_TABS_TOP},
                     {base::Value(true), IDS_CLASSIC_OPTIONS_TABS_SIDE}}));
    AddChoice("side_panel.is_right_aligned", IDS_CLASSIC_OPTIONS_SIDE_PANEL,
              MakeChoices({{base::Value(false), IDS_CLASSIC_OPTIONS_LEFT},
                           {base::Value(true), IDS_CLASSIC_OPTIONS_RIGHT}}));
    AddPageButtons(
        kControlX, kRelated,
        {{IDS_CLASSIC_OPTIONS_APPEARANCE, chrome::kAppearanceSubPage}});
  }

  void AddPerformance() {
    AddSection(IDS_CLASSIC_OPTIONS_PERFORMANCE);
    AddCheck({"performance_tuning.high_efficiency_mode.state",
              IDS_CLASSIC_OPTIONS_MEMORY_SAVER, /*on=*/2, /*off=*/0});
    AddChoice(
        "performance_tuning.high_efficiency_mode.aggressiveness",
        IDS_CLASSIC_OPTIONS_MEMORY_SAVER_HOW,
        MakeChoices(
            {{base::Value(0),
              IDS_SETTINGS_PERFORMANCE_MEMORY_SAVER_MODE_CONSERVATIVE_LABEL},
             {base::Value(1),
              IDS_SETTINGS_PERFORMANCE_MEMORY_SAVER_MODE_MEDIUM_LABEL},
             {base::Value(2),
              IDS_SETTINGS_PERFORMANCE_MEMORY_SAVER_MODE_AGGRESSIVE_LABEL}}));
    AddCheck({"performance_tuning.discard_ring_treatment.enabled",
              IDS_CLASSIC_OPTIONS_INACTIVE_TABS});
    AddCheck({"performance_tuning.intervention_notification.enabled",
              IDS_CLASSIC_OPTIONS_PERFORMANCE_ALERTS});
    std::vector<Choice> tiers;
    tiers.push_back(
        {base::Value(-1),
         l10n_util::GetStringUTF16(IDS_SETTINGS_CPU_PERFORMANCE_TIER_DEFAULT)});
    for (int tier = 0; tier <= 4; ++tier) {
      tiers.push_back({base::Value(tier), base::NumberToString16(tier)});
    }
    AddChoice("cpu_performance_tier_override", IDS_CLASSIC_OPTIONS_CPU_TIER,
              std::move(tiers));
    AddPageButtons(
        kControlX, kRelated,
        {{IDS_CLASSIC_OPTIONS_ACTIVE_SITES, chrome::kPerformanceSubPage}});
  }

  void AddAccessibility() {
    AddSection(IDS_CLASSIC_OPTIONS_ACCESSIBILITY);
    AddCheck({"settings.a11y.focus_highlight",
              IDS_SETTINGS_ACCESSIBILITY_FOCUS_HIGHLIGHT_DESCRIPTION});
    AddCheck({"settings.a11y.caretbrowsing.enabled",
              IDS_SETTINGS_ENABLE_CARET_BROWSING_TITLE});
    AddCheck({"settings.a11y.overscroll_history_navigation",
              IDS_SETTINGS_OVERSCROLL_HISTORY_NAVIGATION_TITLE});
    AddCheck({"settings.toast.alert_level",
              IDS_SETTINGS_ACCESSIBILITY_TOAST_FREQUENCY_TITLE, /*on=*/0,
              /*off=*/1});
    AddCheck({"settings.a11y.enable_ax_tree_fixing",
              IDS_SETTINGS_AX_TREE_FIXING_TITLE});
    AddCheck({"accessibility.captions.live_caption_enabled",
              IDS_CLASSIC_OPTIONS_LIVE_CAPTION});
    AddCheck({"accessibility.captions.live_translate_enabled",
              IDS_SETTINGS_CAPTIONS_ENABLE_LIVE_TRANSLATE_TITLE});
    AddPageButtons(kControlX, kRelated,
                   {{IDS_CLASSIC_OPTIONS_MORE_ACCESSIBILITY, "accessibility"}});
  }

  void AddSystem() {
    AddSection(IDS_CLASSIC_OPTIONS_SYSTEM);
    AddCheck(
        {"background_mode.enabled", IDS_SETTINGS_SYSTEM_BACKGROUND_APPS_LABEL});
    // It needs a restart.
    views::Checkbox* const change =
        AddCheck({"hardware_acceleration_mode.enabled",
                  IDS_SETTINGS_SYSTEM_HARDWARE_ACCELERATION_LABEL});
    change->SetCallback(base::BindRepeating(
        [](HoodList* list, views::Checkbox* box) {
          list->settings_->Set("hardware_acceleration_mode.enabled",
                               base::Value(box->GetChecked()));
          OfferRestart(list);
        },
        base::Unretained(this), base::Unretained(change)));
    AddPageButtons(
        kControlX, kRelated,
        {{IDS_CLASSIC_OPTIONS_AI, chrome::kExperimentalAISettingsSubPage},
         {IDS_CLASSIC_OPTIONS_GOOGLE_SERVICES, "googleServices"}});
    AddPageButtons(kControlX, kRelated,
                   {{IDS_CLASSIC_OPTIONS_ALL, ""},
                    {IDS_CLASSIC_OPTIONS_RESET_EVERYTHING,
                     chrome::kResetProfileSettingsSubPage}});
  }

  // ---- What they're made of

  template <typename T>
  T* AddItem(std::unique_ptr<T> view, int x, int gap) {
    view->SetProperty(views::kMarginsKey, gfx::Insets::TLBR(gap, x, 0, 0));
    return AddChildView(std::move(view));
  }

  void AddSection(int title_id) {
    AddItem(CreateTitle(title_id), kTitleX,
            children().empty() ? 0 : kUnrelated);
  }

  views::Label* AddText(int text_id, int gap) {
    return AddItem(CreateText(l10n_util::GetStringUTF16(text_id)), kTextX, gap);
  }

  // `value` is what it is at first, for the ones made of other settings.
  views::Checkbox* AddCheck(const Check& check,
                            base::Value value = base::Value(),
                            bool is_detail = false) {
    if (!is_detail) {
      defaults_.emplace_back(check.setting, std::move(value));
    }
    return AddItem(CreateCheckbox(*settings_, check),
                   is_detail ? kControlX + 17 : kControlX, kCheckboxGap);
  }

  struct TextChoice {
    base::Value value;
    int text_id;
  };
  template <size_t N>
  static std::vector<Choice> MakeChoices(TextChoice (&&choices)[N]) {
    std::vector<Choice> result;
    for (TextChoice& choice : choices) {
      result.push_back(
          {std::move(choice.value), l10n_util::GetStringUTF16(choice.text_id)});
    }
    return result;
  }

  void AddChoice(const char* setting,
                 int name_id,
                 std::vector<Choice> choices,
                 base::Value value = base::Value()) {
    defaults_.emplace_back(setting, std::move(value));
    AddNamedBox(name_id, CreateCombobox(*settings_, setting,
                                        l10n_util::GetStringUTF16(name_id),
                                        std::move(choices)));
  }

  void AddNamedBox(int name_id, std::unique_ptr<views::Combobox> box) {
    std::vector<std::unique_ptr<views::View>> row;
    row.push_back(CreateText(l10n_util::GetStringUTF16(name_id)));
    row.push_back(std::move(box));
    AddItem(CreateRow(std::move(row), kRelated), kControlX, kRelated);
  }

  struct PageButton {
    int text_id;
    const char* sub_page;
  };
  void AddPageButtons(int x, int gap, const std::vector<PageButton>& buttons) {
    std::vector<std::unique_ptr<views::View>> row;
    for (const PageButton& button : buttons) {
      row.push_back(
          CreatePageButton(button.text_id, browser_, button.sub_page));
    }
    AddItem(CreateRow(std::move(row), kButtonSpacing), x, gap);
  }

  // ---- Page zoom: not a setting like the others

  void AddZoom() {
    zoom_levels_ = zoom::PageZoom::PresetZoomLevels(
        settings_->profile()->GetZoomLevelPrefs()->GetDefaultZoomLevelPref());
    std::vector<ui::SimpleComboboxModel::Item> items;
    for (const double level : zoom_levels_) {
      items.emplace_back(base::NumberToString16(static_cast<int>(
                             blink::ZoomLevelToZoomFactor(level) * 100 + 0.5)) +
                         u"%");
    }
    auto box = std::make_unique<views::Combobox>(
        std::make_unique<ui::SimpleComboboxModel>(std::move(items)));
    box->GetViewAccessibility().SetName(
        l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_ZOOM));
    zoom_box_ = box.get();
    box->SetCallback(
        base::BindRepeating(&HoodList::OnZoomChosen, base::Unretained(this)));
    AddNamedBox(IDS_CLASSIC_OPTIONS_ZOOM, std::move(box));
    settings_->AddUpdate(
        base::BindRepeating(&HoodList::UpdateZoom, base::Unretained(this)));
  }

  void OnZoomChosen() {
    if (const std::optional<size_t> index = zoom_box_->GetSelectedIndex()) {
      settings_->profile()->GetZoomLevelPrefs()->SetDefaultZoomLevelPref(
          zoom_levels_[*index]);
    }
  }

  void UpdateZoom() {
    const double now =
        settings_->profile()->GetZoomLevelPrefs()->GetDefaultZoomLevelPref();
    for (size_t i = 0; i < zoom_levels_.size(); ++i) {
      if (blink::ZoomValuesEqual(zoom_levels_[i], now)) {
        zoom_box_->SetSelectedIndex(i);
      }
    }
  }

  // ---- Downloads

  void UpdateDownloads() {
    const Settings::Setting folder =
        settings_->Get(prefs::kDownloadDefaultDirectory);
    if (folder.value.is_string()) {
      path_->SetText(base::UTF8ToUTF16(folder.value.GetString()));
    }
    browse_->SetEnabled(!folder.locked);
    const bool auto_open =
        DownloadPrefs::FromBrowserContext(settings_->profile())
            ->IsAutoOpenByUserUsed();
    auto_open_text_->SetEnabled(auto_open);
    auto_open_->SetEnabled(auto_open);
  }

  void Browse() {
    if (folder_dialog_) {
      return;
    }
    folder_dialog_ = ui::SelectFileDialog::Create(
        this, std::make_unique<ChromeSelectFilePolicy>(
                  browser_->GetTabStripModel()->GetActiveWebContents()));
    folder_dialog_->SelectFile(
        ui::SelectFileDialog::SELECT_FOLDER,
        l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_DOWNLOADS_LOCATION),
        base::FilePath::FromUTF16Unsafe(path_->GetText()), nullptr, 0,
        base::FilePath::StringType(), GetWidget()->GetNativeWindow());
  }

  // ui::SelectFileDialog::Listener:
  void FileSelected(const ui::SelectedFileInfo& file, int index) override {
    folder_dialog_ = nullptr;
    settings_->Set(prefs::kDownloadDefaultDirectory,
                   base::FilePathToValue(file.path()));
  }
  void FileSelectionCanceled() override { folder_dialog_ = nullptr; }

  const raw_ref<Settings> settings_;
  const raw_ptr<BrowserWindowInterface> browser_;
  // For "Reset to defaults".
  std::vector<std::pair<std::string, base::Value>> defaults_;
  std::vector<double> zoom_levels_;
  raw_ptr<views::Combobox> zoom_box_ = nullptr;
  raw_ptr<views::Label> path_ = nullptr;
  raw_ptr<views::MdTextButton> browse_ = nullptr;
  raw_ptr<views::Label> auto_open_text_ = nullptr;
  raw_ptr<views::MdTextButton> auto_open_ = nullptr;
  scoped_refptr<ui::SelectFileDialog> folder_dialog_;
};

BEGIN_METADATA(HoodList)
END_METADATA

// advanced_page_view.cc in Chrome 5: the list, and a button below it.
class UnderTheHoodPage : public FixedPage {
  METADATA_HEADER(UnderTheHoodPage, FixedPage)

 public:
  UnderTheHoodPage(Settings& settings, BrowserWindowInterface* browser) {
    auto scroll = views::ScrollView::CreateScrollViewWithBorder();
    scroll->SetBackgroundColor(SK_ColorWHITE);
    // As wide as there is room for, and as high as that makes it.
    scroll->ClipHeightTo(0, kListBounds.height());
    scroll->SetHorizontalScrollBarMode(
        views::ScrollView::ScrollBarMode::kDisabled);
    list_ = scroll->SetContents(std::make_unique<HoodList>(settings, browser));
    Add(std::move(scroll), kListBounds.x(), kListBounds.y(),
        kListBounds.width(), kListBounds.height());
    Add(CreateButton(IDS_CLASSIC_OPTIONS_RESET,
                     base::BindRepeating(&UnderTheHoodPage::AskToReset,
                                         base::Unretained(this))),
        kResetBounds.x(), kResetBounds.y(), kResetBounds.width(),
        kResetBounds.height());
  }

 private:
  void AskToReset() {
    chrome::ShowQuestionMessageBoxAsync(
        GetWidget()->GetNativeWindow(),
        l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_TITLE),
        l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_RESET_TEXT),
        base::BindOnce(&UnderTheHoodPage::OnAnswer,
                       weak_factory_.GetWeakPtr()));
  }

  void OnAnswer(chrome::MessageBoxResult result) {
    if (result == chrome::MESSAGE_BOX_RESULT_YES) {
      list_->ResetAll();
    }
  }

  raw_ptr<HoodList> list_;
  base::WeakPtrFactory<UnderTheHoodPage> weak_factory_{this};
};

BEGIN_METADATA(UnderTheHoodPage)
END_METADATA

}  // namespace

std::unique_ptr<views::View> CreateUnderTheHoodPage(
    Settings& settings,
    BrowserWindowInterface* browser) {
  return std::make_unique<UnderTheHoodPage>(settings, browser);
}

}  // namespace classic_options
