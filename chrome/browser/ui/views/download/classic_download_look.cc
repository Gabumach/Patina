// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/download/classic_download_look.h"

#include <algorithm>

#include "base/functional/bind.h"
#include "chrome/grit/theme_resources.h"
#include "third_party/skia/include/core/SkPath.h"
#include "third_party/skia/include/core/SkPathBuilder.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/scoped_canvas.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/view.h"

namespace {

// Above and below the two lines of text, and between them.
constexpr int kVerticalPadding = 3;
constexpr int kVerticalTextPadding = 2;

const gfx::ImageSkia& Picture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

// A part of the box: its top and its bottom, and a picture that is stretched
// between them.
struct Column {
  int top;
  int middle;
  int bottom;
};

// The box is a left edge, a center of any width and a right edge.
struct Body {
  Column left;
  Column center;
  Column right;
};

// IDR_DOWNLOAD_BUTTON_<part>_TOP, _MIDDLE and _BOTTOM, with an ending.
#define COLUMN(part, ending)                    \
  {IDR_DOWNLOAD_BUTTON_##part##_TOP##ending,    \
   IDR_DOWNLOAD_BUTTON_##part##_MIDDLE##ending, \
   IDR_DOWNLOAD_BUTTON_##part##_BOTTOM##ending}

constexpr Body kNormalBody = {COLUMN(LEFT, ), COLUMN(CENTER, ),
                              COLUMN(RIGHT, )};
constexpr Body kHotBody = {COLUMN(LEFT, _H), COLUMN(CENTER, _H),
                           COLUMN(RIGHT, _H)};
constexpr Body kPushedBody = {COLUMN(LEFT, _P), COLUMN(CENTER, _P),
                              COLUMN(RIGHT, _P)};
// A box without a menu is round at the right too. "DD" is the drop-down.
constexpr Body kNoMenuBody = {COLUMN(LEFT, ), COLUMN(CENTER, ),
                              COLUMN(RIGHT, _NO_DD)};
constexpr Column kNormalMenu = COLUMN(MENU, );
constexpr Column kPushedMenu = COLUMN(MENU, _P);

#undef COLUMN

int WidthOf(const Column& column) {
  return Picture(column.top).width();
}

// Chrome 5: PaintBitmaps().
void PaintColumn(gfx::Canvas* canvas,
                 const Column& column,
                 const gfx::Rect& bounds) {
  const gfx::ImageSkia& top = Picture(column.top);
  const gfx::ImageSkia& middle = Picture(column.middle);
  const gfx::ImageSkia& bottom = Picture(column.bottom);
  const auto paint = [&](const gfx::ImageSkia& picture, int y, int height) {
    canvas->DrawImageInt(picture, 0, 0, picture.width(), picture.height(),
                         bounds.x(), y, bounds.width(), height,
                         /*filter=*/false);
  };
  const int middle_y = bounds.y() + top.height();
  const int bottom_y = bounds.bottom() - bottom.height();
  paint(top, bounds.y(), top.height());
  paint(middle, middle_y, bottom_y - middle_y);
  paint(bottom, bottom_y, bottom.height());
}

void PaintBody(gfx::Canvas* canvas, const Body& body, gfx::Rect bounds) {
  const int left = WidthOf(body.left);
  const int right = WidthOf(body.right);
  const int center = bounds.width() - left - right;
  PaintColumn(canvas, body.left,
              {bounds.x(), bounds.y(), left, bounds.height()});
  PaintColumn(canvas, body.center,
              {bounds.x() + left, bounds.y(), center, bounds.height()});
  PaintColumn(canvas, body.right,
              {bounds.right() - right, bounds.y(), right, bounds.height()});
}

int GetBoxHeight(const gfx::FontList& font_list) {
  return std::max(
      2 * kVerticalPadding + 2 * ClassicDownloadLook::GetTextHeight(font_list) +
          kVerticalTextPadding,
      2 * kVerticalPadding + Picture(kNormalBody.left.top).height() +
          Picture(kNormalBody.left.bottom).height());
}

int GetHeight(const gfx::FontList& font_list) {
  return std::max(2 * kVerticalPadding +
                      2 * ClassicDownloadLook::GetTextHeight(font_list) +
                      kVerticalTextPadding,
                  ClassicDownloadLook::kRingSize);
}

// Chrome 5: PaintDownloadProgress(). An empty ring, and as much of a green one
// on it as is downloaded.
void PaintRing(gfx::Canvas* canvas,
               int x,
               int percent_done,
               base::TimeDelta running_time) {
  constexpr int kSize = ClassicDownloadLook::kRingSize;
  canvas->DrawImageInt(Picture(IDR_DOWNLOAD_PROGRESS_BACKGROUND_16), x, 0);

  // 12 o'clock.
  float start = -90;
  float sweep = 360 * std::min(percent_done, 100) / 100.0f;
  if (percent_done < 0) {
    // Nobody knows how much is left: a piece of 50 degrees that jumps by 12
    // degrees every 150 ms.
    start += running_time.IntDiv(base::Milliseconds(150)) * 12 % 360;
    sweep = 50;
  }
  if (sweep == 0) {
    return;
  }

  const gfx::ImageSkia& green = Picture(IDR_DOWNLOAD_PROGRESS_FOREGROUND_16);
  if (sweep >= 359) {
    canvas->DrawImageInt(green, x, 0);
    return;
  }
  const SkPath slice = SkPathBuilder()
                           .moveTo(x + kSize / 2, kSize / 2)
                           .arcTo(SkRect::MakeXYWH(x, 0, kSize, kSize), start,
                                  sweep, /*forceMoveTo=*/false)
                           .close()
                           .detach();
  gfx::ScopedCanvas scoped_canvas(canvas);
  canvas->ClipPath(slice, /*do_anti_alias=*/true);
  canvas->DrawImageInt(green, x, 0);
}

}  // namespace

ClassicDownloadLook::ClassicDownloadLook(views::View* item,
                                         views::Button* body,
                                         views::Button* menu_button)
    : AnimationDelegateViews(item),
      item_(item),
      body_(body),
      menu_button_(menu_button) {
  body_subscription_ = body_->AddStateChangedCallback(base::BindRepeating(
      &ClassicDownloadLook::OnButtonStateChanged, base::Unretained(this), body_,
      base::Unretained(&body_hover_animation_)));
  menu_subscription_ =
      menu_button_->AddStateChangedCallback(base::BindRepeating(
          &ClassicDownloadLook::OnButtonStateChanged, base::Unretained(this),
          menu_button_, base::Unretained(&menu_hover_animation_)));
}

ClassicDownloadLook::~ClassicDownloadLook() = default;

// static
gfx::Size ClassicDownloadLook::GetSize(const gfx::FontList& font_list) {
  return gfx::Size(WidthOf(kNormalBody.left) + kRingSize + kTextWidth +
                       WidthOf(kNormalBody.right) + GetMenuWidth(),
                   GetHeight(font_list));
}

// static
gfx::Size ClassicDownloadLook::GetWarningSize(const gfx::FontList& font_list,
                                              const gfx::Size& contents,
                                              bool has_menu) {
  return gfx::Size(
      WidthOf(kNormalBody.left) + contents.width() +
          (has_menu ? WidthOf(kNormalBody.right) + GetMenuWidth()
                    : WidthOf(kNoMenuBody.right)),
      std::max(GetHeight(font_list), 2 * kVerticalPadding + contents.height()));
}

// static
int ClassicDownloadLook::GetTextHeight(const gfx::FontList& font_list) {
  return font_list.GetHeight() - 1;
}

// static
int ClassicDownloadLook::GetLeftEdgeWidth() {
  return WidthOf(kNormalBody.left);
}

// static
int ClassicDownloadLook::GetMenuWidth() {
  return WidthOf(kNormalMenu);
}

void ClassicDownloadLook::Layout() {
  gfx::Rect bounds = item_->GetLocalBounds();
  if (menu_button_->GetVisible()) {
    gfx::Rect menu = bounds;
    menu.set_x(std::max(0, bounds.right() - GetMenuWidth()));
    menu.set_width(bounds.right() - menu.x());
    menu_button_->SetBoundsRect(menu);
    bounds.set_width(menu.x());
  }
  body_->SetBoundsRect(bounds);
}

void ClassicDownloadLook::Paint(gfx::Canvas* canvas,
                                const gfx::FontList& font_list,
                                const Contents& contents,
                                bool menu_open) {
  const int text_height = GetTextHeight(font_list);
  const int box_height = GetBoxHeight(font_list);
  const int box_y = std::max(0, (item_->height() - box_height) / 2);
  const int text_x = item_->GetMirroredXWithWidthInView(kRingSize, kTextWidth);
  const bool has_status = !contents.status.empty();

  // The status comes first. The box is a bit transparent and covers it, that
  // makes the text lighter.
  if (has_status) {
    SkColor color = contents.status_color;
    if (color_utils::GetRelativeLuminance(color) > 0.5f) {
      // Light text on a dark theme. That has to get darker instead.
      constexpr double kDarker = 0.8;
      color = SkColorSetRGB(SkColorGetR(color) * kDarker,
                            SkColorGetG(color) * kDarker,
                            SkColorGetB(color) * kDarker);
    }
    canvas->DrawStringRect(
        contents.status, font_list, color,
        gfx::Rect(text_x,
                  box_y + kVerticalPadding + text_height + kVerticalTextPadding,
                  kTextWidth, text_height));
  }

  PaintBox(canvas, box_y, box_height, /*is_warning=*/false,
           menu_button_->GetVisible(), menu_open);

  canvas->DrawStringRect(
      contents.name, font_list, contents.name_color,
      gfx::Rect(text_x,
                box_y + (has_status ? kVerticalPadding
                                    : (box_height - text_height) / 2),
                kTextWidth, text_height));

  // Chrome 5: no ring without an icon.
  if (!contents.icon) {
    return;
  }
  const int ring_x = item_->GetMirroredXWithWidthInView(0, kRingSize);
  if (contents.in_progress) {
    PaintRing(canvas, ring_x, contents.percent_done, contents.running_time);
  } else if (contents.complete_opacity > 0) {
    canvas->DrawImageInt(Picture(IDR_DOWNLOAD_PROGRESS_FOREGROUND_16), ring_x,
                         0,
                         static_cast<uint8_t>(contents.complete_opacity * 255));
  }
  canvas->DrawImageInt(
      *contents.icon,
      item_->GetMirroredXWithWidthInView(kIconOffset, contents.icon->width()),
      kIconOffset, contents.enabled ? 255 : 120);
}

void ClassicDownloadLook::PaintWarningBox(gfx::Canvas* canvas,
                                          const gfx::FontList& font_list,
                                          bool has_menu,
                                          bool menu_open) {
  const int box_height = GetBoxHeight(font_list);
  PaintBox(canvas, std::max(0, (item_->height() - box_height) / 2), box_height,
           /*is_warning=*/true, has_menu, menu_open);
}

void ClassicDownloadLook::AnimationProgressed(const gfx::Animation* animation) {
  item_->SchedulePaint();
}

void ClassicDownloadLook::OnButtonStateChanged(
    views::Button* button,
    gfx::SlideAnimation* hover_animation) {
  const views::Button::ButtonState state = button->GetState();
  if (state == views::Button::STATE_HOVERED ||
      state == views::Button::STATE_PRESSED) {
    hover_animation->Show();
  } else {
    hover_animation->Hide();
  }
  item_->SchedulePaint();
}

void ClassicDownloadLook::PaintBox(gfx::Canvas* canvas,
                                   int box_y,
                                   int box_height,
                                   bool is_warning,
                                   bool has_menu,
                                   bool menu_open) {
  const int menu_width = has_menu ? GetMenuWidth() : 0;
  const gfx::Rect body_bounds(0, box_y, item_->width() - menu_width,
                              box_height);
  const Body* body = has_menu ? &kNormalBody : &kNoMenuBody;
  // A new item starts with no width and grows.
  if (body_bounds.width() <= WidthOf(body->left) + WidthOf(body->right)) {
    return;
  }

  // There are only pictures for left to right.
  gfx::ScopedCanvas scoped_canvas(canvas);
  scoped_canvas.FlipIfRTL(item_->width());

  if (!is_warning && body_->GetState() == views::Button::STATE_PRESSED) {
    body = &kPushedBody;
  }
  PaintBody(canvas, *body, body_bounds);
  if (!is_warning && body_hover_animation_.GetCurrentValue() > 0) {
    canvas->SaveLayerAlpha(
        static_cast<uint8_t>(body_hover_animation_.GetCurrentValue() * 255));
    PaintBody(canvas, kHotBody, body_bounds);
    canvas->Restore();
  }

  if (!has_menu) {
    return;
  }
  const Column& menu =
      menu_open || menu_button_->GetState() == views::Button::STATE_PRESSED
          ? kPushedMenu
          : kNormalMenu;
  const gfx::Rect menu_bounds(body_bounds.right(), box_y, menu_width,
                              box_height);
  PaintColumn(canvas, menu, menu_bounds);
  if (menu_hover_animation_.GetCurrentValue() > 0) {
    // Chrome 5 and 25 have pictures for the mouse over the menu button
    // (IDR_DOWNLOAD_BUTTON_MENU_*_H), but never used them. They draw the same
    // ones a second time, and that's only a bit brighter.
    canvas->SaveLayerAlpha(
        static_cast<uint8_t>(menu_hover_animation_.GetCurrentValue() * 255));
    PaintColumn(canvas, menu, menu_bounds);
    canvas->Restore();
  }
}
