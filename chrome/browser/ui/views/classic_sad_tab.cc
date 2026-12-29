// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/classic_sad_tab.h"

#include <algorithm>
#include <memory>
#include <utility>

#include "base/strings/strcat.h"
#include "cc/paint/paint_flags.h"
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
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/image/image_skia_operations.h"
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

// Chrome 47 and 66: sad_tab_view.cc, with the distances of a real window.
struct GrayStyle {
  SkColor background;
  SkColor picture;
  SkColor title;
  SkColor text;
  SkColor link;
  int least_space_above;
  int least_space_below;
  int picture_title_gap;
  int title_text_gap;
  int line_height;
  int text_button_gap;
};
constexpr GrayStyle kGray47 = {SkColorSetRGB(0xFB, 0xFB, 0xFB),
                               SkColorSetRGB(0x5A, 0x5A, 0x5A),
                               SK_ColorBLACK,
                               SkColorSetRGB(0x6D, 0x6D, 0x6D),
                               SkColorSetRGB(0x6D, 0x6D, 0x6D),
                               35,
                               24,
                               36,
                               10,
                               24,
                               37};
constexpr GrayStyle kGray66 = {SK_ColorWHITE,
                               SkColorSetRGB(0x75, 0x75, 0x75),
                               SkColorSetRGB(0x21, 0x21, 0x21),
                               SkColorSetRGB(0x75, 0x75, 0x75),
                               SkColorSetRGB(0x19, 0x67, 0xD2),
                               18,
                               16,
                               20,
                               12,
                               20,
                               13};
constexpr int kGrayWidth = 600;
constexpr int kGrayMargin = 24;

const GrayStyle& GetGrayStyle() {
  return classic::Numbers().sad_tab_style >= 66 ? kGray66 : kGray47;
}

// Chrome 47: views::BlueButton.
class BlueButton : public views::MdTextButton {
  METADATA_HEADER(BlueButton, views::MdTextButton)

 public:
  BlueButton(PressedCallback callback, const std::u16string& text)
      : MdTextButton(std::move(callback), text) {
    SetEnabledTextColors(SK_ColorWHITE);
    SetCustomPadding(gfx::Insets::VH(7, 15));
    views::FocusRing::Remove(this);
  }

  // views::View:
  void OnPaintBackground(gfx::Canvas* canvas) override {
    const bool is_hot = GetState() == STATE_HOVERED;
    const bool is_pressed = GetState() == STATE_PRESSED;
    cc::PaintFlags flags;
    flags.setAntiAlias(true);
    flags.setColor(SkColorSetRGB(0x2B, 0x67, 0xCE));
    gfx::RectF bounds(GetLocalBounds());
    canvas->DrawRoundRect(bounds, 2, flags);
    bounds.Inset(1);
    flags.setColor(is_pressed ? SkColorSetRGB(0x48, 0x86, 0xEE)
                   : is_hot   ? SkColorSetRGB(0x64, 0x9E, 0xFF)
                              : SkColorSetRGB(0x5A, 0x97, 0xFF));
    canvas->DrawRoundRect(bounds, 1, flags);
    if (!is_pressed) {
      canvas->FillRect(gfx::Rect(2, 1, width() - 4, 1),
                       SkColorSetRGB(0x64, 0x9E, 0xFF));
    }
  }
};

BEGIN_METADATA(BlueButton)
END_METADATA

}  // namespace

ClassicSadTab::ClassicSadTab(const Contents& contents,
                             base::RepeatingClosure button_callback,
                             base::RepeatingClosure help_callback) {
  if (classic::Numbers().sad_tab_style >= 47) {
    InitGray(contents, std::move(button_callback), std::move(help_callback));
    return;
  }

  const bool is_chrome25 = classic::Numbers().sad_tab_style == 25;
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

void ClassicSadTab::InitGray(const Contents& contents,
                             base::RepeatingClosure button_callback,
                             base::RepeatingClosure help_callback) {
  const GrayStyle& style = GetGrayStyle();
  SetBackground(views::CreateSolidBackground(style.background));

  auto* image = AddChildView(std::make_unique<views::ImageView>());
  image->SetImage(
      ui::ImageModel::FromImageSkia(gfx::ImageSkiaOperations::CreateColorMask(
          *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(
              IDR_ERA47_SAD_TAB),
          style.picture)));
  rows_.push_back(image);

  title_ = AddChildView(CreateLabel(
      l10n_util::GetStringUTF16(IDS_SAD_TAB_TITLE), style.background));
  title_->SetFontList(
      gfx::FontList().Derive(8, gfx::Font::NORMAL, gfx::Font::Weight::NORMAL));
  title_->SetEnabledColor(style.title);
  title_->SetMultiLine(true);
  title_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  rows_.push_back(title_);

  std::u16string message = contents.repeated_message;
  if (message.empty()) {
    message = l10n_util::GetStringUTF16(IDS_SAD_TAB_MESSAGE);
  }
  for (const std::u16string& advice : contents.repeated_advice) {
    base::StrAppend(&message, {u"\n\u2022 ", advice});
  }
  message_ = AddChildView(CreateLabel(message, style.background));
  message_->SetFontList(gfx::FontList());
  message_->SetEnabledColor(style.text);
  message_->SetMultiLine(true);
  message_->SetLineHeight(style.line_height);
  message_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  rows_.push_back(message_);

  link_ = AddChildView(
      CreateLink(IDS_LEARN_MORE, std::move(help_callback), style.background));
  link_->SetFontList(gfx::FontList());
  link_->SetEnabledColor(style.link);
  if (classic::Numbers().sad_tab_style >= 66) {
    link_->SetForceUnderline(false);
    button_ = AddChildView(std::make_unique<views::MdTextButton>(
        std::move(button_callback), contents.button_title));
    button_->SetStyle(ui::ButtonStyle::kProminent);
  } else {
    button_ = AddChildView(std::make_unique<BlueButton>(
        std::move(button_callback), contents.button_title));
  }

  error_code_ =
      AddChildView(CreateLabel(contents.error_code, style.background));
  error_code_->SetFontList(gfx::FontList());
  error_code_->SetEnabledColor(SkColorSetA(style.text, 0x99));
  error_code_->SetSelectable(true);
}

void ClassicSadTab::LayoutGray() {
  const GrayStyle& style = GetGrayStyle();
  button_->SetMinSize(gfx::Size());
  const int block_width =
      std::max(0, std::min(width() - 2 * kGrayMargin, kGrayWidth));
  title_->SizeToFit(block_width);
  message_->SizeToFit(block_width);
  const gfx::Size image = rows_[0]->GetPreferredSize();
  const gfx::Size button = button_->GetPreferredSize();
  const gfx::Size link = link_->GetPreferredSize();
  const int block_height = image.height() + style.picture_title_gap +
                           title_->height() + style.title_text_gap +
                           message_->height() + style.text_button_gap +
                           button.height();
  // A third of what's left is above.
  const int free_height =
      std::max(0, height() - block_height - style.least_space_above -
                      style.least_space_below);
  const int x = (width() - block_width) / 2;
  int y = style.least_space_above + free_height / 3;
  rows_[0]->SetBounds(x, y, image.width(), image.height());
  y += image.height() + style.picture_title_gap;
  title_->SetPosition(gfx::Point(x, y));
  y += title_->height() + style.title_text_gap;
  message_->SetPosition(gfx::Point(x, y));
  y += message_->height() + style.text_button_gap;
  button_->SetBounds(x + block_width - button.width(), y, button.width(),
                     button.height());
  link_->SetBounds(x, y + (button.height() - link.height()) / 2, link.width(),
                   link.height());
  y += button.height();

  const gfx::Size size = error_code_->GetPreferredSize();
  const int error_code_y = height() - kErrorCodeMargin - size.height();
  error_code_->SetBounds(x, error_code_y, size.width(), size.height());
  error_code_->SetVisible(error_code_y >= y);
}

void ClassicSadTab::Layout(PassKey) {
  if (link_) {
    LayoutGray();
    return;
  }

  // Not wider than its longest line, so that the block is in the middle.
  message_->SizeToFit(0);
  message_->SizeToFit(
      std::min(static_cast<int>(width() * kMessageSize),
               message_->GetPreferredSize(views::SizeBounds()).width()));

  // Not the era's number: it can change while the page is there.
  const bool is_chrome25 = button_ != nullptr;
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
