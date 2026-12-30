// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/exclusive_access/classic_fullscreen_message.h"

#include <memory>
#include <utility>

#include "cc/paint/paint_flags.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/classic/classic_era.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/shadow_value.h"
#include "ui/gfx/skia_paint_util.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/link.h"
#include "ui/views/layout/box_layout.h"

namespace {

constexpr int kSpaceBetweenTexts = 30;
// A site can have a very long name.
constexpr int kMaxMessageWidth = 700;

// Chrome 5, the black one.
constexpr int kBlackPadding = 8;
constexpr float kBlackOpacity = 0.7f;
constexpr int kBlackFontDelta = 8;  // ResourceBundle::LargeFont.

// Chrome 25, the white one.
constexpr int kWhitePadding = 10;
constexpr int kWhiteShadow = 20;
constexpr int kWhiteDistanceFromTop = 15;
constexpr int kWhiteCorner = 4;
constexpr int kWhiteFontDelta = 3;  // ResourceBundle::MediumFont.

// Chrome 47: the same, larger and lower.
constexpr int kLaterPadding = 15;
constexpr int kLaterDistanceFromTop = 25;
constexpr int kLaterCorner = 2;
constexpr SkColor kLaterTextColor = SkColorSetRGB(0x33, 0x33, 0x33);
constexpr SkColor kLaterBackColor = SkColorSetRGB(0xFB, 0xFB, 0xFB);

bool IsLater() {
  return classic::Numbers().full_screen_message_style == 47;
}

// Chrome 66, the dark one.
constexpr int kNewerDistanceFromTop = 45;

}  // namespace

ClassicFullscreenMessage::ClassicFullscreenMessage(base::RepeatingClosure exit)
    : is_newer_(classic::Numbers().full_screen_message_style >= 66),
      is_black_(classic::Numbers().full_screen_message_style == 5) {
  if (is_newer_) {
    return;
  }
  SetBackground(nullptr);
  SetBorder(
      views::CreateEmptyBorder(gfx::Insets(is_black_ ? 0 : kWhiteShadow)));
  SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal,
      gfx::Insets(is_black_   ? kBlackPadding
                  : IsLater() ? kLaterPadding
                              : kWhitePadding),
      kSpaceBetweenTexts));

  const SkColor text_color = is_black_   ? SK_ColorWHITE
                             : IsLater() ? kLaterTextColor
                                         : SK_ColorBLACK;
  const SkColor back_color = is_black_   ? SK_ColorBLACK
                             : IsLater() ? kLaterBackColor
                                         : SK_ColorWHITE;
  const int font_delta = is_black_ ? kBlackFontDelta : kWhiteFontDelta;
  message_ = AddChildView(std::make_unique<views::Label>());
  link_ = AddChildView(std::make_unique<views::Link>());
  for (views::Label* const label :
       {message_.get(), (views::Label*)link_.get()}) {
    label->SetFontList(label->font_list().DeriveWithSizeDelta(font_delta));
    label->SetEnabledColor(text_color);
    label->SetBackgroundColor(back_color);
    label->SetAutoColorReadabilityEnabled(false);
  }
  message_->SetElideBehavior(gfx::ELIDE_HEAD);
  message_->SetMaximumWidthSingleLine(kMaxMessageWidth);
  link_->SetForceUnderline(true);
  link_->SetCallback(std::move(exit));
}

ClassicFullscreenMessage::~ClassicFullscreenMessage() = default;

void ClassicFullscreenMessage::SetTexts(const std::u16string& all,
                                        const std::u16string& message,
                                        const std::u16string& link) {
  UpdateContent(all);
  if (is_newer_) {
    return;
  }
  // 156's own text, with keys drawn as boxes.
  children()[0]->SetVisible(false);
  message_->SetText(message);
  message_->SetVisible(!message.empty());
  link_->SetText(link);
  link_->SetVisible(!link.empty());
  InvalidateLayout();
}

// static
int ClassicFullscreenMessage::GetDistanceFromTop() {
  if (Fades()) {
    return kNewerDistanceFromTop;
  }
  if (IsLater()) {
    return kLaterDistanceFromTop;
  }
  return classic::Numbers().full_screen_message_style == 5
             ? 0
             : kWhiteDistanceFromTop;
}

// static
float ClassicFullscreenMessage::GetOpacity() {
  return classic::Numbers().full_screen_message_style == 5 ? kBlackOpacity
                                                           : 1.0f;
}

// static
bool ClassicFullscreenMessage::Fades() {
  return classic::Numbers().full_screen_message_style >= 66;
}

void ClassicFullscreenMessage::OnPaint(gfx::Canvas* canvas) {
  if (is_newer_) {
    SubtleNotificationView::OnPaint(canvas);
    return;
  }
  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  gfx::RectF box(GetLocalBounds());
  if (is_black_) {
    // Only the lower corners are round, the others are above the screen.
    box.set_y(-kBlackPadding);
    box.set_height(box.height() + kBlackPadding);
    flags.setColor(SK_ColorBLACK);
    canvas->DrawRoundRect(box, kBlackPadding, flags);
    return;
  }

  box.Inset(kWhiteShadow);
  cc::PaintFlags shadow = flags;
  shadow.setColor(IsLater() ? kLaterBackColor : SK_ColorWHITE);
  shadow.setLooper(gfx::CreateShadowDrawLooper(
      {gfx::ShadowValue(gfx::Vector2d(0, 2), 12, SkColorSetARGB(90, 0, 0, 0)),
       gfx::ShadowValue(gfx::Vector2d(0, 0), 2, SkColorSetARGB(90, 0, 0, 0))}));
  canvas->DrawRoundRect(box, IsLater() ? kLaterCorner : kWhiteCorner, shadow);
}

BEGIN_METADATA(ClassicFullscreenMessage)
END_METADATA
