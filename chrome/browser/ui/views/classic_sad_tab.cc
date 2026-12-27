// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/classic_sad_tab.h"

#include <algorithm>
#include <memory>
#include <utility>

#include "base/strings/strcat.h"
#include "chrome/grit/branded_strings.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "components/strings/grit/components_strings.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/gfx/font_list.h"
#include "ui/views/background.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/focus_ring.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/link.h"
#include "ui/views/layout/box_layout.h"

namespace {

// Chrome 5: sad_tab_view.cc. Chrome 25 had the same colors and another one for
// killed pages.
constexpr SkColor kCrashColor = SkColorSetRGB(35, 48, 64);
constexpr SkColor kKillColor = SkColorSetRGB(57, 48, 88);
constexpr float kMessageSize = 0.65f;

// Chrome 5: the picture is this much above the middle.
constexpr int kSadTabOffset = -64;
constexpr int kIconTitleSpacing = 20;
constexpr int kTitleMessageSpacing = 15;

// Chrome 25: between all rows, which are in the middle together.
constexpr int kPadding = 20;

// 156's error code is new here, so it's small and out of the way.
constexpr SkColor kErrorCodeColor = SkColorSetARGB(0x99, 255, 255, 255);
constexpr int kErrorCodeMargin = 10;

std::unique_ptr<views::Label> CreateLabel(const std::u16string& text,
                                          SkColor background) {
  auto label = std::make_unique<views::Label>(text);
  label->SetFontList(
      gfx::FontList().Derive(1, gfx::Font::NORMAL, gfx::Font::Weight::NORMAL));
  label->SetBackgroundColor(background);
  label->SetEnabledColor(SK_ColorWHITE);
  return label;
}

std::unique_ptr<views::Link> CreateLink(int text_id,
                                        base::RepeatingClosure callback,
                                        SkColor background) {
  auto link = std::make_unique<views::Link>(l10n_util::GetStringUTF16(text_id));
  link->SetFontList(
      gfx::FontList().Derive(1, gfx::Font::NORMAL, gfx::Font::Weight::NORMAL));
  link->SetBackgroundColor(background);
  link->SetEnabledColor(SK_ColorWHITE);
  link->SetForceUnderline(true);
  link->SetCallback(std::move(callback));
  // 156's blue ring would be around it from the start.
  views::FocusRing::Remove(link.get());
  return link;
}

}  // namespace

ClassicSadTab::ClassicSadTab(const Contents& contents,
                             base::RepeatingClosure button_callback,
                             base::RepeatingClosure help_callback) {
  const bool is_chrome25 = classic::Numbers().sad_tab_has_button;
  const bool shows_killed = is_chrome25 && contents.was_killed;
  const SkColor color = shows_killed ? kKillColor : kCrashColor;
  SetBackground(views::CreateSolidBackground(color));

  auto* image = AddChildView(std::make_unique<views::ImageView>());
  image->SetImage(ui::ImageModel::FromImageSkia(
      *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(
          shows_killed ? IDR_ERA25_KILLED_TAB : IDR_CLASSIC_SAD_TAB)));
  rows_.push_back(image);

  title_ = AddChildView(CreateLabel(
      l10n_util::GetStringUTF16(shows_killed ? IDS_CLASSIC_KILLED_TAB_TITLE
                                             : IDS_CLASSIC_SAD_TAB_TITLE),
      color));
  title_->SetFontList(
      gfx::FontList().Derive(2, gfx::Font::NORMAL, gfx::Font::Weight::BOLD));
  rows_.push_back(title_);

  std::u16string message = contents.repeated_message;
  if (message.empty()) {
    if (shows_killed) {
      message = l10n_util::GetStringFUTF16(
          IDS_CLASSIC_KILLED_TAB_MESSAGE,
          l10n_util::GetStringUTF16(IDS_SHORT_PRODUCT_NAME));
    } else {
      message =
          l10n_util::GetStringUTF16(is_chrome25 ? IDS_CLASSIC_SAD_TAB_MESSAGE_25
                                                : IDS_CLASSIC_SAD_TAB_MESSAGE);
    }
  }
  for (const std::u16string& advice : contents.repeated_advice) {
    base::StrAppend(&message, {u"\n\u2022 ", advice});
  }
  message_ = AddChildView(CreateLabel(message, color));
  message_->SetMultiLine(true);
  // Chrome 5 drew several lines from the left, in a block that's in the middle.
  message_->SetHorizontalAlignment(
      is_chrome25 && contents.repeated_advice.empty() ? gfx::ALIGN_CENTER
                                                      : gfx::ALIGN_LEFT);
  rows_.push_back(message_);

  if (is_chrome25) {
    button_ = AddChildView(std::make_unique<views::MdTextButton>(
        std::move(button_callback), contents.button_title));
    rows_.push_back(button_);
  }

  if (is_chrome25 && !shows_killed) {
    // "If you're seeing this frequently, try these suggestions."
    size_t offset = 0;
    const std::u16string text = l10n_util::GetStringFUTF16(
        IDS_CLASSIC_SAD_TAB_HELP_MESSAGE, std::u16string(), &offset);
    auto* row = AddChildView(std::make_unique<views::View>());
    row->SetLayoutManager(std::make_unique<views::BoxLayout>());
    row->AddChildView(CreateLabel(text.substr(0, offset), color));
    row->AddChildView(CreateLink(IDS_CLASSIC_SAD_TAB_HELP_LINK,
                                 std::move(help_callback), color));
    row->AddChildView(CreateLabel(text.substr(offset), color));
    rows_.push_back(row);
  } else {
    rows_.push_back(AddChildView(
        CreateLink(IDS_LEARN_MORE, std::move(help_callback), color)));
  }

  error_code_ = AddChildView(CreateLabel(contents.error_code, color));
  error_code_->SetFontList(gfx::FontList());
  error_code_->SetEnabledColor(kErrorCodeColor);
  error_code_->SetSelectable(true);
}

ClassicSadTab::~ClassicSadTab() = default;

void ClassicSadTab::Layout(PassKey) {
  // Not wider than its longest line, so that the block is in the middle.
  message_->SizeToFit(0);
  message_->SizeToFit(
      std::min(static_cast<int>(width() * kMessageSize),
               message_->GetPreferredSize(views::SizeBounds()).width()));

  const bool is_chrome25 = classic::Numbers().sad_tab_has_button;
  const auto GetGapBefore = [&](size_t row) {
    if (is_chrome25) {
      return kPadding;
    }
    return row == 1 ? kIconTitleSpacing : kTitleMessageSpacing;
  };
  const auto GetRowSize = [&](views::View* row) {
    return row == message_ ? row->size() : row->GetPreferredSize();
  };

  int y;
  if (is_chrome25) {
    int height = 0;
    for (size_t i = 0; i < rows_.size(); ++i) {
      height += GetRowSize(rows_[i]).height() + (i ? kPadding : 0);
    }
    y = std::max(kPadding, (this->height() - height) / 2);
  } else {
    y = (height() - GetRowSize(rows_[0]).height()) / 2 + kSadTabOffset;
  }

  for (size_t i = 0; i < rows_.size(); ++i) {
    y += i ? GetGapBefore(i) : 0;
    const gfx::Size size = GetRowSize(rows_[i]);
    rows_[i]->SetBounds((width() - size.width()) / 2, y, size.width(),
                        size.height());
    y += size.height();
  }

  const gfx::Size size = error_code_->GetPreferredSize();
  const int error_code_y = height() - kErrorCodeMargin - size.height();
  error_code_->SetBounds((width() - size.width()) / 2, error_code_y,
                         size.width(), size.height());
  error_code_->SetVisible(error_code_y >= y);
}

BEGIN_METADATA(ClassicSadTab)
END_METADATA
