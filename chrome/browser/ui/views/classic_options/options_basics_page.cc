// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/prefs/session_startup_pref.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/search_engines/template_url_service_factory.h"
#include "chrome/browser/search_engines/ui_thread_search_terms_data.h"
#include "chrome/browser/shell_integration.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/classic_options/options_controls.h"
#include "chrome/browser/ui/views/classic_options/options_pages.h"
#include "chrome/browser/ui/views/classic_options/options_settings.h"
#include "chrome/common/pref_names.h"
#include "chrome/common/webui_url_constants.h"
#include "chrome/grit/generated_resources.h"
#include "components/constrained_window/constrained_window_views.h"
#include "components/search_engines/template_url.h"
#include "components/search_engines/template_url_data.h"
#include "components/search_engines/template_url_service.h"
#include "components/search_engines/template_url_service_observer.h"
#include "components/search_engines/util.h"
#include "components/url_formatter/url_fixer.h"
#include "content/public/browser/web_contents.h"
#include "ui/base/interaction/element_identifier.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/dialog_model.h"
#include "ui/base/models/simple_combobox_model.h"
#include "ui/base/models/table_model.h"
#include "ui/base/models/table_model_observer.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/color/color_id.h"
#include "ui/resources/grit/ui_resources.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/checkbox.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/combobox/combobox.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/scroll_view.h"
#include "ui/views/controls/table/table_view.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/controls/textfield/textfield_controller.h"
#include "ui/views/widget/widget.h"
#include "url/gurl.h"

namespace classic_options {

namespace {

constexpr int kTitleX = 17;
constexpr int kControlsX = 185;
constexpr int kControlsWidth = 372;
constexpr int kButtonHeight = 26;
constexpr SkColor kIsDefaultColor = SkColorSetRGB(0, 135, 0);
constexpr SkColor kIsNotDefaultColor = SkColorSetRGB(135, 0, 0);

enum RadioGroup { kStartup = 1, kHomePage };

DEFINE_LOCAL_ELEMENT_IDENTIFIER_VALUE(kUrlField);

// "example.com" -> http://example.com/
GURL ToUrl(std::u16string_view text) {
  return url_formatter::FixupURL(
      base::UTF16ToUTF8(base::TrimWhitespace(text, base::TRIM_ALL)),
      std::string());
}

// The pages to open at startup.
class PagesModel : public ui::TableModel {
 public:
  const std::vector<std::string>& urls() const { return urls_; }
  void SetUrls(std::vector<std::string> urls) {
    if (urls != urls_) {
      urls_ = std::move(urls);
      if (observer_) {
        observer_->OnModelChanged();
      }
    }
  }

  // ui::TableModel:
  size_t RowCount() const override { return urls_.size(); }
  std::u16string GetText(size_t row, int column) const override {
    return base::UTF8ToUTF16(urls_[row]);
  }
  ui::ImageModel GetIcon(size_t row) const override {
    return ui::ImageModel::FromImage(
        ui::ResourceBundle::GetSharedInstance().GetNativeImageNamed(
            IDR_DEFAULT_FAVICON));
  }
  void SetObserver(ui::TableModelObserver* observer) override {
    observer_ = observer;
  }

 private:
  std::vector<std::string> urls_;
  raw_ptr<ui::TableModelObserver> observer_ = nullptr;
};

// general_page_view.cc in Chrome 5.
class BasicsPage : public FixedPage,
                   public views::TextfieldController,
                   public TemplateURLServiceObserver {
  METADATA_HEADER(BasicsPage, FixedPage)

 public:
  BasicsPage(Settings& settings, BrowserWindowInterface* browser)
      : settings_(settings),
        browser_(browser),
        engines_(TemplateURLServiceFactory::GetForProfile(settings.profile())) {
    AddStartup();
    AddLine(210);
    AddHomePage();
    AddLine(323);
    AddSearch();
    AddLine(421);
    AddDefaultBrowser();
  }
  ~BasicsPage() override {
    if (engines_) {
      engines_->RemoveObserver(this);
    }
    // The table uses the model.
    pages_table_ = nullptr;
    RemoveAllChildViews();
  }

 private:
  // ---- On startup

  void AddStartup() {
    Add(CreateTitle(IDS_CLASSIC_OPTIONS_STARTUP), kTitleX, 23);
    // Chrome 5: "Open the home page". 156 always opens the New Tab page.
    AddStartupRadio(IDS_CLASSIC_OPTIONS_STARTUP_NEW_TAB,
                    SessionStartupPref::kPrefValueNewTab, 23);
    AddStartupRadio(IDS_CLASSIC_OPTIONS_STARTUP_LAST,
                    SessionStartupPref::kPrefValueLast, 50);
    AddStartupRadio(IDS_CLASSIC_OPTIONS_STARTUP_PAGES,
                    SessionStartupPref::kPrefValueURLs, 77);

    auto table = std::make_unique<views::TableView>(
        &pages_model_, std::vector<ui::TableColumn>{ui::TableColumn()},
        views::TableType::kIconAndText, /*single_selection=*/false);
    table->GetViewAccessibility().SetName(
        l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_STARTUP_PAGES));
    pages_table_ = table.get();
    Add(views::TableView::CreateScrollViewWithTable(std::move(table)),
        kControlsX, 96, 277, 94);
    add_page_ = AddPagesButton(IDS_CLASSIC_OPTIONS_STARTUP_ADD,
                               &BasicsPage::AskForPage, 96);
    remove_page_ = AddPagesButton(IDS_CLASSIC_OPTIONS_STARTUP_REMOVE,
                                  &BasicsPage::RemovePages, 130);
    use_current_ = AddPagesButton(IDS_CLASSIC_OPTIONS_STARTUP_CURRENT,
                                  &BasicsPage::UseCurrentPages, 164);
    settings_->AddUpdate(base::BindRepeating(&BasicsPage::UpdateStartup,
                                             base::Unretained(this)));
  }

  void AddStartupRadio(int text_id, int value, int y) {
    Add(CreateRadio(
            *settings_, prefs::kRestoreOnStartup, text_id, kStartup,
            base::BindRepeating(
                [](BasicsPage* page, int own_value) {
                  return page->GetStartup() == own_value;
                },
                base::Unretained(this), value),
            base::BindRepeating(&BasicsPage::Set, base::Unretained(this),
                                prefs::kRestoreOnStartup, value)),
        kControlsX, y);
  }

  views::MdTextButton* AddPagesButton(int text_id,
                                      void (BasicsPage::*click)(),
                                      int y) {
    return Add(CreateButton(text_id,
                            base::BindRepeating(click, base::Unretained(this))),
               470, y, 87, kButtonHeight);
  }

  void Set(const char* setting, int value) {
    settings_->Set(setting, base::Value(value));
  }

  int GetStartup() {
    const int value =
        settings_->Get(prefs::kRestoreOnStartup).value.GetIfInt().value_or(0);
    // The last pages and these: as in 156's settings.
    return value == SessionStartupPref::kPrefValueLastAndURLs
               ? SessionStartupPref::kPrefValueLast
               : value;
  }

  void UpdateStartup() {
    const Settings::Setting pages =
        settings_->Get(prefs::kURLsToRestoreOnStartup);
    std::vector<std::string> urls;
    if (pages.value.is_list()) {
      for (const base::Value& url : pages.value.GetList()) {
        if (url.is_string()) {
          urls.push_back(url.GetString());
        }
      }
    }
    pages_model_.SetUrls(std::move(urls));
    const bool enabled =
        !pages.locked && GetStartup() == SessionStartupPref::kPrefValueURLs;
    pages_table_->SetEnabled(enabled);
    views::TableStyle style{.windows_list = true};
    if (!enabled) {
      style.background_tokens.background = ui::kColorNativeBtnFace;
    }
    pages_table_->SetTableStyle(style);
    add_page_->SetEnabled(enabled);
    remove_page_->SetEnabled(enabled && !pages_model_.urls().empty());
    use_current_->SetEnabled(enabled);
  }

  void SavePages(const std::vector<std::string>& urls) {
    base::ListValue list;
    for (const std::string& url : urls) {
      list.Append(url);
    }
    settings_->Set(prefs::kURLsToRestoreOnStartup,
                   base::Value(std::move(list)));
  }

  void AskForPage() {
    auto delegate = std::make_unique<ui::DialogModelDelegate>();
    ui::DialogModelDelegate* const dialog = delegate.get();
    constrained_window::ShowBrowserModal(
        ui::DialogModel::Builder(std::move(delegate))
            .SetTitle(l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_ADD_TITLE))
            .AddTextfield(
                kUrlField,
                l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_ADD_URL),
                std::u16string())
            .AddOkButton(
                base::BindOnce(
                    [](base::WeakPtr<BasicsPage> page,
                       ui::DialogModelDelegate* dialog) {
                      if (page) {
                        page->AddPage(dialog->dialog_model()
                                          ->GetTextfieldByUniqueId(kUrlField)
                                          ->text());
                      }
                    },
                    weak_factory_.GetWeakPtr(), base::Unretained(dialog)),
                ui::DialogModel::Button::Params().SetLabel(
                    l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_ADD_BUTTON)))
            .AddCancelButton(base::DoNothing())
            .SetInitiallyFocusedField(kUrlField)
            .Build(),
        GetWidget()->GetNativeWindow());
  }

  void AddPage(std::u16string_view text) {
    const GURL url = ToUrl(text);
    if (url.is_valid()) {
      std::vector<std::string> urls = pages_model_.urls();
      urls.push_back(url.spec());
      SavePages(urls);
    }
  }

  void RemovePages() {
    std::vector<std::string> urls;
    for (size_t i = 0; i < pages_model_.urls().size(); ++i) {
      if (!pages_table_->selection_model().IsSelected(i)) {
        urls.push_back(pages_model_.urls()[i]);
      }
    }
    SavePages(urls);
  }

  void UseCurrentPages() {
    std::vector<std::string> urls;
    TabStripModel* const tabs = browser_->GetTabStripModel();
    for (int i = 0; i < tabs->count(); ++i) {
      const GURL& url = tabs->GetWebContentsAt(i)->GetVisibleURL();
      if (url.is_valid()) {
        urls.push_back(url.spec());
      }
    }
    SavePages(urls);
  }

  // ---- Home page

  void AddHomePage() {
    Add(CreateTitle(IDS_CLASSIC_OPTIONS_HOME), kTitleX, 236);
    AddHomeRadio(IDS_CLASSIC_OPTIONS_HOME_NEW_TAB, true, 236);
    AddHomeRadio(IDS_CLASSIC_OPTIONS_HOME_URL, false, 264);
    auto field = std::make_unique<views::Textfield>();
    field->GetViewAccessibility().SetName(
        l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_HOME_URL));
    field->set_controller(this);
    home_field_ = Add(std::move(field), 299, 255, 258, 21);
    settings_->AddUpdate(base::BindRepeating(&BasicsPage::UpdateHomePage,
                                             base::Unretained(this)));
    Add(CreateCheckbox(*settings_, {prefs::kShowHomeButton,
                                    IDS_CLASSIC_OPTIONS_HOME_BUTTON}),
        kControlsX, 292);
  }

  void AddHomeRadio(int text_id, bool new_tab, int y) {
    Add(CreateRadio(*settings_, prefs::kHomePageIsNewTabPage, text_id,
                    kHomePage,
                    base::BindRepeating(
                        [](BasicsPage* page, bool own_value) {
                          return page->IsHomeNewTab() == own_value;
                        },
                        base::Unretained(this), new_tab),
                    base::BindRepeating(
                        [](BasicsPage* page, bool own_value) {
                          page->settings_->Set(prefs::kHomePageIsNewTabPage,
                                               base::Value(own_value));
                        },
                        base::Unretained(this), new_tab)),
        kControlsX, y);
  }

  bool IsHomeNewTab() {
    return settings_->Get(prefs::kHomePageIsNewTabPage)
        .value.GetIfBool()
        .value_or(true);
  }

  void UpdateHomePage() {
    const Settings::Setting home = settings_->Get(prefs::kHomePage);
    // Not while it's being typed.
    if (!home_field_->HasFocus() && home.value.is_string()) {
      home_field_->SetText(base::UTF8ToUTF16(home.value.GetString()));
    }
    home_field_->SetEnabled(!home.locked && !IsHomeNewTab());
  }

  // views::TextfieldController:
  void ContentsChanged(views::Textfield* sender,
                       const std::u16string& new_contents) override {
    if (sender == suggest_field_) {
      OnSuggestUrlChanged(new_contents);
      return;
    }
    const GURL url = ToUrl(new_contents);
    if (url.is_valid()) {
      settings_->Set(prefs::kHomePage, base::Value(url.spec()));
    }
  }

  // ---- Default search

  static std::string GetUserSuggestUrl(const TemplateURL& engine) {
    const std::string& url = engine.suggestions_url();
    if (!url.ends_with(kUserSuggestionsUrlMark)) {
      return std::string();
    }
    TemplateURLData data;
    data.SetURL(url.substr(
        0, url.size() - std::string_view(kUserSuggestionsUrlMark).size()));
    TemplateURL t_url(data);
    return base::UTF16ToUTF8(
        t_url.url_ref().DisplayURL(UIThreadSearchTermsData()));
  }

  void OnSuggestUrlChanged(const std::u16string& new_contents) {
    if (!engines_) {
      return;
    }
    const TemplateURL* const dse = engines_->GetDefaultSearchProvider();
    TemplateURL* const engine =
        dse ? engines_->GetTemplateURLForKeyword(dse->keyword()) : nullptr;
    if (!engine || engine->type() != TemplateURL::NORMAL ||
        engines_->is_default_search_managed()) {
      return;
    }
    const std::string raw = base::UTF16ToUTF8(new_contents);
    if (raw.empty()) {
      suggest_field_->SetInvalid(false);
      if (!GetUserSuggestUrl(*engine).empty()) {
        engines_->SetUserSuggestionsUrl(engine, std::string());
      }
      return;
    }
    const SearchTermsData& terms = engines_->search_terms_data();
    const std::string url = GetFixedUpSearchEngineUrl(raw, terms);
    if (url.empty()) {
      suggest_field_->SetInvalid(true);
      return;
    }
    TemplateURLData data;
    data.SetURL(url);
    TemplateURL t_url(data);
    const TemplateURLRef& ref = t_url.url_ref();
    const bool valid =
        ref.IsValid(terms) && ref.SupportsReplacement(terms) &&
        GURL(ref.ReplaceSearchTerms(TemplateURLRef::SearchTermsArgs(u"foo"),
                                    terms))
            .is_valid();
    suggest_field_->SetInvalid(!valid);
    if (valid && raw != GetUserSuggestUrl(*engine)) {
      engines_->SetUserSuggestionsUrl(engine, url);
    }
  }

  void AddSearch() {
    Add(CreateTitle(IDS_CLASSIC_OPTIONS_SEARCH), kTitleX, 349);
    auto box = std::make_unique<views::Combobox>(
        std::make_unique<ui::SimpleComboboxModel>(
            std::vector<ui::SimpleComboboxModel::Item>()));
    box->GetViewAccessibility().SetName(
        l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_SEARCH));
    box->SetCallback(base::BindRepeating(&BasicsPage::OnEngineChosen,
                                         base::Unretained(this)));
    engine_box_ = Add(std::move(box), kControlsX, 342, 148, 23);
    Add(CreatePageButton(IDS_CLASSIC_OPTIONS_SEARCH_MANAGE, browser_,
                         chrome::kSearchEnginesSubPage),
        341, 341, 87, kButtonHeight);
    Add(CreateText(u"Suggestions URL:"), kControlsX, 382);
    auto suggest = std::make_unique<views::Textfield>();
    suggest->GetViewAccessibility().SetName(u"Suggestions URL");
    suggest->SetPlaceholderText(u"Optional (%s for query)");
    suggest->set_controller(this);
    suggest_field_ = Add(std::move(suggest), 299, 372, 258, 21);
    if (engines_) {
      engines_->AddObserver(this);
      engines_->Load();
    }
    OnTemplateURLServiceChanged();
  }

  // TemplateURLServiceObserver:
  void OnTemplateURLServiceChanged() override {
    engine_ids_.clear();
    std::vector<ui::SimpleComboboxModel::Item> items;
    std::optional<size_t> selected;
    const TemplateURL* const now =
        engines_ ? engines_->GetDefaultSearchProvider() : nullptr;
    if (engines_) {
      for (const TemplateURL* const engine : engines_->GetTemplateURLs()) {
        if (engine == now || engines_->ShowInDefaultList(engine)) {
          if (engine == now) {
            selected = items.size();
          }
          items.emplace_back(engine->short_name());
          engine_ids_.push_back(engine->id());
        }
      }
    }
    const bool empty = items.empty();
    engine_box_->SetOwnedModel(
        std::make_unique<ui::SimpleComboboxModel>(std::move(items)));
    if (selected) {
      engine_box_->SetSelectedIndex(selected);
    }
    engine_box_->SetEnabled(!empty && !engines_->is_default_search_managed());
    const bool can_edit_suggest =
        now && now->type() == TemplateURL::NORMAL &&
        !engines_->is_default_search_managed();
    if (!suggest_field_->HasFocus()) {
      suggest_field_->SetText(
          now ? base::UTF8ToUTF16(GetUserSuggestUrl(*now)) : std::u16string());
      suggest_field_->SetInvalid(false);
    }
    suggest_field_->SetEnabled(can_edit_suggest);
  }
  void OnTemplateURLServiceShuttingDown() override {
    engines_->RemoveObserver(this);
    engines_ = nullptr;
  }

  void OnEngineChosen() {
    const std::optional<size_t> index = engine_box_->GetSelectedIndex();
    if (!index || !engines_ || *index >= engine_ids_.size()) {
      return;
    }
    for (TemplateURL* const engine : engines_->GetTemplateURLs()) {
      if (engine->id() == engine_ids_[*index]) {
        if (engine != engines_->GetDefaultSearchProvider() &&
            engines_->CanMakeDefault(engine)) {
          engines_->SetUserSelectedDefaultSearchProvider(engine);
        }
        return;
      }
    }
  }

  // ---- Default browser

  void AddDefaultBrowser() {
    Add(CreateTitle(IDS_CLASSIC_OPTIONS_DEFAULT), kTitleX, 447);
    default_text_ =
        Add(CreateText(std::u16string()), kControlsX, 439, kControlsWidth, 15);
    make_default_ =
        Add(CreateButton(IDS_CLASSIC_OPTIONS_DEFAULT_MAKE,
                         base::BindRepeating(&BasicsPage::MakeDefault,
                                             base::Unretained(this))),
            kControlsX, 462, 0, kButtonHeight);
    make_default_->SetEnabled(false);
    base::MakeRefCounted<shell_integration::DefaultBrowserWorker>()
        ->StartCheckIsDefault(base::BindOnce(&BasicsPage::ShowDefault,
                                             weak_factory_.GetWeakPtr()));
  }

  void MakeDefault() {
    make_default_->SetEnabled(false);
    base::MakeRefCounted<shell_integration::DefaultBrowserWorker>()
        ->StartSetAsDefault(base::BindOnce(&BasicsPage::ShowDefault,
                                           weak_factory_.GetWeakPtr()));
  }

  void ShowDefault(shell_integration::DefaultWebClientState state) {
    const bool is_default = state == shell_integration::IS_DEFAULT;
    const bool is_not = state == shell_integration::NOT_DEFAULT ||
                        state == shell_integration::OTHER_MODE_IS_DEFAULT;
    default_text_->SetText(l10n_util::GetStringUTF16(
        is_default ? IDS_CLASSIC_OPTIONS_DEFAULT_IS
        : is_not   ? IDS_CLASSIC_OPTIONS_DEFAULT_IS_NOT
                   : IDS_CLASSIC_OPTIONS_DEFAULT_UNKNOWN));
    default_text_->SetEnabledColor(is_default ? kIsDefaultColor
                                              : kIsNotDefaultColor);
    make_default_->SetEnabled(is_not);
  }

  const raw_ref<Settings> settings_;
  const raw_ptr<BrowserWindowInterface> browser_;
  raw_ptr<TemplateURLService> engines_;

  PagesModel pages_model_;
  raw_ptr<views::TableView> pages_table_ = nullptr;
  raw_ptr<views::MdTextButton> add_page_ = nullptr;
  raw_ptr<views::MdTextButton> remove_page_ = nullptr;
  raw_ptr<views::MdTextButton> use_current_ = nullptr;
  raw_ptr<views::Textfield> home_field_ = nullptr;
  raw_ptr<views::Combobox> engine_box_ = nullptr;
  raw_ptr<views::Textfield> suggest_field_ = nullptr;
  std::vector<TemplateURLID> engine_ids_;
  raw_ptr<views::Label> default_text_ = nullptr;
  raw_ptr<views::MdTextButton> make_default_ = nullptr;
  base::WeakPtrFactory<BasicsPage> weak_factory_{this};
};

BEGIN_METADATA(BasicsPage)
END_METADATA

}  // namespace

std::unique_ptr<views::View> CreateBasicsPage(Settings& settings,
                                              BrowserWindowInterface* browser) {
  return std::make_unique<BasicsPage>(settings, browser);
}

}  // namespace classic_options
