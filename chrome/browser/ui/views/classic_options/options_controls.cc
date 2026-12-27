// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/classic_options/options_controls.h"

#include <algorithm>
#include <utility>

#include "base/command_line.h"
#include "base/functional/bind.h"
#include "chrome/browser/lifetime/application_lifetime.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "chrome/browser/ui/simple_message_box.h"
#include "chrome/browser/ui/views/classic_options/options_settings.h"
#include "chrome/browser/ui/views/classic_options/options_window.h"
#include "chrome/grit/generated_resources.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/simple_combobox_model.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/checkbox.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/combobox/combobox.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/link.h"
#include "ui/views/layout/box_layout_view.h"
#include "ui/views/widget/widget.h"

namespace classic_options {

namespace {

constexpr SkColor kLineColor = SkColorSetRGB(160, 160, 160);
constexpr int kLineMargin = 8;

bool SameValue(const base::Value& a, const base::Value& b) {
  // 1 and 1.0 are the same here.
  if ((a.is_int() || a.is_double()) && (b.is_int() || b.is_double())) {
    return a.GetDouble() == b.GetDouble();
  }
  return a == b;
}

void UpdateCheckbox(Settings* settings, Check check, views::Checkbox* box) {
  const Settings::Setting setting = settings->Get(check.setting);
  const base::Value& value = setting.value;
  bool on = false;
  bool gray = setting.locked;
  if (value.is_bool()) {
    on = value.GetBool();
  } else if (value.is_int() || value.is_double()) {
    const int number = static_cast<int>(value.GetDouble());
    if (number == check.gray_at) {
      gray = true;
    } else {
      on = check.gray_at ? number == check.on : number != check.off;
    }
  }
  box->SetChecked(on);
  box->SetEnabled(!gray);
}

void ClickCheckbox(Settings* settings, Check check, views::Checkbox* box) {
  const bool on = box->GetChecked();
  settings->Set(check.setting, settings->Get(check.setting).value.is_bool()
                                   ? base::Value(on)
                                   : base::Value(on ? check.on : check.off));
}

// A list to choose from, with the values of its items.
class SettingCombobox : public views::Combobox {
  METADATA_HEADER(SettingCombobox, views::Combobox)

 public:
  SettingCombobox(Settings& settings,
                  const std::string& setting,
                  std::vector<Choice> choices,
                  base::RepeatingClosure chosen)
      : views::Combobox(CreateModel(choices)),
        settings_(settings),
        setting_(setting),
        choices_(std::move(choices)),
        chosen_(std::move(chosen)) {
    SetCallback(base::BindRepeating(&SettingCombobox::OnChosen,
                                    base::Unretained(this)));
  }

  void Update() {
    const Settings::Setting setting = settings_->Get(setting_);
    const auto it = std::ranges::find_if(choices_, [&](const Choice& choice) {
      return SameValue(choice.value, setting.value);
    });
    if (it != choices_.end()) {
      SetSelectedIndex(it - choices_.begin());
    }
    SetEnabled(!setting.locked);
  }

 private:
  static std::unique_ptr<ui::ComboboxModel> CreateModel(
      const std::vector<Choice>& choices) {
    std::vector<ui::SimpleComboboxModel::Item> items;
    for (const Choice& choice : choices) {
      items.emplace_back(choice.text);
    }
    return std::make_unique<ui::SimpleComboboxModel>(std::move(items));
  }

  void OnChosen() {
    if (const std::optional<size_t> index = GetSelectedIndex()) {
      settings_->Set(setting_, choices_[*index].value.Clone());
      if (chosen_) {
        chosen_.Run();
      }
    }
  }

  const raw_ref<Settings> settings_;
  const std::string setting_;
  const std::vector<Choice> choices_;
  const base::RepeatingClosure chosen_;
};

BEGIN_METADATA(SettingCombobox)
END_METADATA

void UpdateRadio(Settings* settings,
                 const std::string& setting,
                 const base::RepeatingCallback<bool()>& is_on,
                 views::RadioButton* radio) {
  if (is_on.Run()) {
    radio->SetChecked(true);
  }
  radio->SetEnabled(!settings->Get(setting).locked);
}

void OpenPage(BrowserWindowInterface* browser, const std::string& sub_page) {
  chrome::ShowSettingsSubPage(browser, sub_page);
  CloseWindow();
}

}  // namespace

std::unique_ptr<views::Checkbox> CreateCheckbox(Settings& settings,
                                                const Check& check) {
  auto box = std::make_unique<views::Checkbox>(
      l10n_util::GetStringUTF16(check.text_id));
  box->SetMultiLine(true);
  box->SetCallback(base::BindRepeating(&ClickCheckbox,
                                       base::Unretained(&settings), check,
                                       base::Unretained(box.get())));
  settings.AddUpdate(base::BindRepeating(&UpdateCheckbox,
                                         base::Unretained(&settings), check,
                                         base::Unretained(box.get())));
  return box;
}

std::unique_ptr<views::Combobox> CreateCombobox(Settings& settings,
                                                const std::string& setting,
                                                std::u16string name,
                                                std::vector<Choice> choices,
                                                base::RepeatingClosure chosen) {
  auto box = std::make_unique<SettingCombobox>(
      settings, setting, std::move(choices), std::move(chosen));
  box->GetViewAccessibility().SetName(std::move(name));
  settings.AddUpdate(base::BindRepeating(&SettingCombobox::Update,
                                         base::Unretained(box.get())));
  return box;
}

std::unique_ptr<views::RadioButton> CreateRadio(
    Settings& settings,
    const std::string& setting,
    int text_id,
    int group,
    base::RepeatingCallback<bool()> is_on,
    base::RepeatingClosure choose) {
  auto radio = std::make_unique<views::RadioButton>(
      l10n_util::GetStringUTF16(text_id), group);
  radio->SetCallback(std::move(choose));
  // Later, when the others of the group are there too.
  settings.AddUpdate(
      base::BindRepeating(&UpdateRadio, base::Unretained(&settings), setting,
                          std::move(is_on), base::Unretained(radio.get())));
  settings.UpdateSoon();
  return radio;
}

std::unique_ptr<views::Label> CreateText(std::u16string text) {
  auto label = std::make_unique<views::Label>(std::move(text));
  label->SetFontList(gfx::FontList());
  label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  label->SetMultiLine(true);
  label->SetLineHeight(gfx::FontList().GetHeight());
  return label;
}

std::unique_ptr<views::Label> CreateTitle(int text_id) {
  auto label = CreateText(l10n_util::GetStringUTF16(text_id));
  label->SetMultiLine(false);
  label->SetFontList(gfx::FontList().DeriveWithWeight(gfx::Font::Weight::BOLD));
  return label;
}

std::unique_ptr<views::MdTextButton> CreateButton(
    int text_id,
    base::RepeatingClosure click) {
  return std::make_unique<views::MdTextButton>(
      std::move(click), l10n_util::GetStringUTF16(text_id));
}

std::unique_ptr<views::MdTextButton> CreatePageButton(
    int text_id,
    BrowserWindowInterface* browser,
    std::string_view sub_page) {
  return CreateButton(text_id,
                      base::BindRepeating(&OpenPage, base::Unretained(browser),
                                          std::string(sub_page)));
}

std::unique_ptr<views::Link> CreateLink(int text_id,
                                        base::RepeatingClosure click) {
  auto link = std::make_unique<views::Link>(l10n_util::GetStringUTF16(text_id));
  link->SetFontList(gfx::FontList());
  link->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  link->SetCallback(std::move(click));
  return link;
}

std::unique_ptr<views::View> CreateRow(
    std::vector<std::unique_ptr<views::View>> views,
    int spacing) {
  auto row = std::make_unique<views::BoxLayoutView>();
  row->SetBetweenChildSpacing(spacing);
  row->SetCrossAxisAlignment(views::BoxLayout::CrossAxisAlignment::kCenter);
  for (std::unique_ptr<views::View>& view : views) {
    row->AddChildView(std::move(view));
  }
  return row;
}

void OfferRestart(views::View* from) {
  chrome::ShowQuestionMessageBoxAsync(
      from->GetWidget()->GetNativeWindow(),
      l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_TITLE),
      l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_RESTART),
      base::BindOnce([](chrome::MessageBoxResult result) {
        if (result == chrome::MESSAGE_BOX_RESULT_YES) {
          chrome::AttemptRestart();
        }
      }));
}

FixedPage::FixedPage() = default;
FixedPage::~FixedPage() = default;

void FixedPage::Layout(PassKey) {
  for (const Place& place : places_) {
    gfx::Rect bounds = place.bounds;
    if (bounds.width() == 0) {
      bounds.set_width(place.view->GetPreferredSize({}).width());
    }
    if (bounds.height() == 0) {
      bounds.set_height(place.view->GetHeightForWidth(bounds.width()));
      bounds.Offset(0, -bounds.height() / 2);
    }
    place.view->SetBoundsRect(bounds);
  }
}

void FixedPage::OnPaint(gfx::Canvas* canvas) {
  for (const int y : lines_) {
    canvas->FillRect(gfx::Rect(kLineMargin + 1, y, width() - 19, 1),
                     kLineColor);
  }
}

BEGIN_METADATA(FixedPage)
END_METADATA

}  // namespace classic_options
