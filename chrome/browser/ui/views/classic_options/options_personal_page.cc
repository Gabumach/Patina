// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/themes/theme_service.h"
#include "chrome/browser/themes/theme_service_factory.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "chrome/browser/ui/singleton_tabs.h"
#include "chrome/browser/ui/views/classic_options/options_controls.h"
#include "chrome/browser/ui/views/classic_options/options_pages.h"
#include "chrome/browser/ui/views/classic_options/options_settings.h"
#include "chrome/browser/ui/views/classic_options/options_window.h"
#include "chrome/common/webui_url_constants.h"
#include "chrome/grit/generated_resources.h"
#include "components/autofill/core/common/autofill_prefs.h"
#include "components/password_manager/core/common/password_manager_pref_names.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/combobox/combobox.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/link.h"
#include "url/gurl.h"

namespace classic_options {

namespace {

constexpr int kTitleX = 17;
constexpr int kControlsX = 185;
constexpr int kControlsWidth = 372;
constexpr int kButtonHeight = 26;
constexpr char kThemesUrl[] =
    "https://chromewebstore.google.com/category/themes";

enum RadioGroup { kPasswords = 10, kAutofill };

// content_page_view.cc in Chrome 5.
class PersonalStuffPage : public FixedPage {
  METADATA_HEADER(PersonalStuffPage, FixedPage)

 public:
  PersonalStuffPage(Settings& settings, BrowserWindowInterface* browser)
      : settings_(settings), browser_(browser) {
    AddSync();
    AddLine(99);
    AddPasswords();
    AddLine(229);
    AddAutofill();
    AddLine(321);
    Add(CreateTitle(IDS_CLASSIC_OPTIONS_BROWSING_DATA), kTitleX, 347);
    Add(CreatePageButton(IDS_CLASSIC_OPTIONS_IMPORT, browser_,
                         chrome::kImportDataSubPage),
        kControlsX, 339, 0, kButtonHeight);
    AddLine(387);
    AddThemes();
  }

 private:
  void AddSync() {
    Add(CreateTitle(IDS_CLASSIC_OPTIONS_SYNC), kTitleX, 23);
    Add(CreateText(l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_SYNC_TEXT)),
        kControlsX, 15, kControlsWidth, 32);
    views::View* const sync =
        Add(CreatePageButton(IDS_CLASSIC_OPTIONS_SYNC_SETUP, browser_,
                             chrome::kSyncSetupSubPage),
            kControlsX, 53, 0, kButtonHeight);
    // New: the profile.
    Add(CreatePageButton(IDS_CLASSIC_OPTIONS_PROFILE, browser_,
                         chrome::kManageProfileSubPage),
        kControlsX + sync->GetPreferredSize({}).width() + 9, 53, 0,
        kButtonHeight);
  }

  void AddPasswords() {
    Add(CreateTitle(IDS_CLASSIC_OPTIONS_PASSWORDS), kTitleX, 125);
    Add(CreatePasswordRadio(IDS_CLASSIC_OPTIONS_PASSWORDS_OFFER, true),
        kControlsX, 125);
    Add(CreatePasswordRadio(IDS_CLASSIC_OPTIONS_PASSWORDS_NEVER, false),
        kControlsX, 152);
    Add(CreateButton(IDS_CLASSIC_OPTIONS_PASSWORDS_SHOW,
                     base::BindRepeating(
                         [](BrowserWindowInterface* browser) {
                           chrome::ShowPasswordManager(browser);
                           CloseWindow();
                         },
                         base::Unretained(browser_))),
        kControlsX, 183, 0, kButtonHeight);
  }

  std::unique_ptr<views::RadioButton> CreatePasswordRadio(int text_id,
                                                          bool offer) {
    const char* const setting =
        password_manager::prefs::kCredentialsEnableService;
    return CreateRadio(
        *settings_, setting, text_id, kPasswords,
        base::BindRepeating(&PersonalStuffPage::Is, base::Unretained(this),
                            setting, offer),
        base::BindRepeating(&PersonalStuffPage::Set, base::Unretained(this),
                            setting, offer));
  }

  void AddAutofill() {
    Add(CreateTitle(IDS_CLASSIC_OPTIONS_AUTOFILL), kTitleX, 255);
    Add(CreateAutofillRadio(IDS_CLASSIC_OPTIONS_AUTOFILL_ON, true), kControlsX,
        255);
    views::View* const off =
        Add(CreateAutofillRadio(IDS_CLASSIC_OPTIONS_AUTOFILL_OFF, false),
            kControlsX, 282);
    // Chrome 5 had it only once there was something to fill in.
    Add(CreatePageButton(IDS_CLASSIC_OPTIONS_AUTOFILL_CHANGE, browser_,
                         chrome::kAutofillSubPage),
        kControlsX + off->GetPreferredSize({}).width() + 40, 269, 0,
        kButtonHeight);
  }

  // Addresses and cards are two settings today.
  std::unique_ptr<views::RadioButton> CreateAutofillRadio(int text_id,
                                                          bool enable) {
    return CreateRadio(
        *settings_, autofill::prefs::kAutofillProfileEnabled, text_id,
        kAutofill,
        base::BindRepeating(
            [](PersonalStuffPage* page, bool on) {
              return on ==
                     (page->Is(autofill::prefs::kAutofillProfileEnabled,
                               true) ||
                      page->Is(autofill::prefs::kAutofillCreditCardEnabled,
                               true));
            },
            base::Unretained(this), enable),
        base::BindRepeating(
            [](PersonalStuffPage* page, bool on) {
              page->Set(autofill::prefs::kAutofillProfileEnabled, on);
              page->Set(autofill::prefs::kAutofillCreditCardEnabled, on);
            },
            base::Unretained(this), enable));
  }

  void AddThemes() {
    Add(CreateTitle(IDS_CLASSIC_OPTIONS_THEMES), kTitleX, 418);
    ThemeService* const themes =
        ThemeServiceFactory::GetForProfile(settings_->profile());
    views::MdTextButton* const reset =
        Add(CreateButton(IDS_CLASSIC_OPTIONS_THEMES_RESET,
                         base::BindRepeating(&ThemeService::UseDefaultTheme,
                                             base::Unretained(themes))),
            kControlsX, 405, 0, kButtonHeight);
    settings_->AddUpdate(base::BindRepeating(
        [](ThemeService* service, views::MdTextButton* button) {
          button->SetEnabled(!service->UsingDefaultTheme());
        },
        base::Unretained(themes), base::Unretained(reset)));
    Add(CreateLink(IDS_CLASSIC_OPTIONS_THEMES_GET,
                   base::BindRepeating(
                       [](BrowserWindowInterface* browser) {
                         ShowSingletonTab(browser, GURL(kThemesUrl));
                         CloseWindow();
                       },
                       base::Unretained(browser_))),
        kControlsX + reset->GetPreferredSize({}).width() + 9, 418);
  }

  bool Is(const char* setting, bool value) {
    return settings_->Get(setting).value.GetIfBool() == value;
  }
  void Set(const char* setting, bool value) {
    settings_->Set(setting, base::Value(value));
  }

  const raw_ref<Settings> settings_;
  const raw_ptr<BrowserWindowInterface> browser_;
};

BEGIN_METADATA(PersonalStuffPage)
END_METADATA

}  // namespace

std::unique_ptr<views::View> CreatePersonalStuffPage(
    Settings& settings,
    BrowserWindowInterface* browser) {
  return std::make_unique<PersonalStuffPage>(settings, browser);
}

}  // namespace classic_options
