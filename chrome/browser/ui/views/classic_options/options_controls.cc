// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/classic_options/options_controls.h"

#include <algorithm>
#include <map>
#include <utility>

#include "base/command_line.h"
#include "base/functional/bind.h"
#include "chrome/browser/lifetime/application_lifetime.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "chrome/browser/ui/simple_message_box.h"
#include "chrome/browser/ui/views/classic_options/clear_data_window.h"
#include "chrome/browser/ui/views/classic_options/options_settings.h"
#include "chrome/browser/ui/views/classic_options/options_window.h"
#include "chrome/common/webui_url_constants.h"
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
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget.h"

namespace classic_options {

namespace {

constexpr SkColor kLineColor = SkColorSetRGB(160, 160, 160);
// In English. Other languages can get a wider window, see GetExtraWidth().
constexpr int kPageWidth = 574;
constexpr int kTitleSpace = 8;
// What ends here or further right goes along with the right edge.
constexpr int kRightColumnX = 460;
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
  if (sub_page == chrome::kClearBrowserDataSubPage) {
    // Has its own window, over this one.
    std::unique_ptr<views::MdTextButton> button =
        CreateButton(text_id, base::RepeatingClosure());
    button->SetCallback(base::BindRepeating(
        [](BrowserWindowInterface* browser, views::View* button) {
          ShowClearDataWindowOver(browser,
                                  button->GetWidget()->GetNativeWindow());
        },
        base::Unretained(browser), base::Unretained(button.get())));
    return button;
  }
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

int FixedPage::GetExtraWidth() const {
  int right = 0;
  for (const gfx::Rect& bounds : GetAllBounds(0)) {
    right = std::max(right, bounds.right());
  }
  return right > kPageWidth ? right + kLineMargin - kPageWidth : 0;
}

void FixedPage::Layout(PassKey) {
  const std::vector<gfx::Rect> all =
      GetAllBounds(std::max(0, width() - kPageWidth));
  for (size_t i = 0; i < places_.size(); ++i) {
    places_[i].view->SetBoundsRect(all[i]);
  }
}

std::vector<gfx::Rect> FixedPage::GetAllBounds(int extra) const {
  // The titles on the left, and where the rest starts. "Under the Hood" has
  // none: there, the list with a width of its own is what's on the left.
  int title_x = kPageWidth;
  for (const Place& place : places_) {
    title_x = std::min(title_x, place.bounds.x());
  }
  const bool has_titles =
      std::ranges::any_of(places_, [title_x](const Place& place) {
        return place.bounds.x() == title_x && place.bounds.width() == 0;
      });
  int controls_x = kPageWidth;
  int titles_right = 0;
  for (const Place& place : places_) {
    if (place.bounds.x() == title_x) {
      titles_right = std::max(
          titles_right, title_x + place.view->GetPreferredSize({}).width());
    } else {
      controls_x = std::min(controls_x, place.bounds.x());
    }
  }
  const int move =
      has_titles ? std::max(0, titles_right + kTitleSpace - controls_x) : 0;

  std::vector<gfx::Rect> all;
  for (const Place& place : places_) {
    gfx::Rect& bounds = all.emplace_back(place.bounds);
    if (bounds.width() == 0) {
      bounds.set_width(place.view->GetPreferredSize({}).width());
      if (has_titles) {
        bounds.Offset(bounds.x() == title_x ? 0 : move, 0);
      } else if (bounds.right() >= kRightColumnX) {
        bounds.Offset(extra, 0);
      }
    } else if (bounds.x() >= kRightColumnX ||
               (bounds.right() >= kRightColumnX &&
                views::IsViewClass<views::MdTextButton>(place.view))) {
      bounds.Offset(std::max(move, extra), 0);
    } else {
      bounds.Offset(move, 0);
      if (bounds.right() - move >= kRightColumnX) {
        bounds.set_width(bounds.width() + std::max(0, extra - move));
      }
    }
    if (bounds.height() == 0) {
      bounds.set_height(place.view->GetHeightForWidth(bounds.width()));
      bounds.Offset(0, -bounds.height() / 2);
    }
  }
  MakeRoomForLongTexts(all);
  return all;
}

// The numbers are for English. Other languages often need more.
void FixedPage::MakeRoomForLongTexts(std::vector<gfx::Rect>& all) const {
  // Buttons that are in one column get wider together, to the left.
  std::map<int, int> missing;  // By x.
  const auto is_fixed_button = [&](size_t i) {
    return places_[i].bounds.width() != 0 &&
           views::IsViewClass<views::MdTextButton>(places_[i].view);
  };
  for (size_t i = 0; i < all.size(); ++i) {
    if (is_fixed_button(i)) {
      int& extra = missing[places_[i].bounds.x()];
      extra = std::max(extra, places_[i].view->GetPreferredSize({}).width() -
                                  all[i].width());
    }
  }
  for (size_t i = 0; i < all.size(); ++i) {
    if (is_fixed_button(i)) {
      const int extra = missing[places_[i].bounds.x()];
      all[i].Offset(-extra, 0);
      all[i].set_width(all[i].width() + extra);
    }
  }

  // What was next to each other stays next to each other: the one with a width
  // of its own, like a text field, gets smaller.
  constexpr int kSpace = 6;
  for (size_t i = 0; i < all.size(); ++i) {
    const gfx::Rect& before = places_[i].bounds;
    if (before.width() == 0 || is_fixed_button(i)) {
      continue;
    }
    for (size_t j = 0; j < all.size(); ++j) {
      if (i == j || all[i].y() >= all[j].bottom() ||
          all[j].y() >= all[i].bottom()) {
        continue;
      }
      if (places_[j].bounds.x() < before.x()) {
        const int x = std::max(all[i].x(), all[j].right() + kSpace);
        all[i].SetHorizontalBounds(x, std::max(x, all[i].right()));
      } else if (places_[j].bounds.x() >= before.right()) {
        const int right = std::min(all[i].right(), all[j].x() - kSpace);
        all[i].SetHorizontalBounds(all[i].x(), std::max(all[i].x(), right));
      }
    }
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
