// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/bookmarks/classic_bubble_border.h"

#include <algorithm>

#include "cc/paint/paint_flags.h"
#include "chrome/grit/theme_resources.h"
#include "third_party/skia/include/core/SkPathBuilder.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rounded_corners_f.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/views/view.h"

namespace {

// Chrome 5: BubbleBorder::GetCornerRadius()
constexpr int kCornerRadius = 4;
// "The height inside the arrow image, in pixels."
constexpr int kArrowInteriorHeight = 7;
// How far the arrow's middle is from the side: half the arrow (19 / 2) and the
// widest corner picture (10). Chrome 5 calculated it in InitClass().
constexpr int kArrowXOffset = 19;
// How far the bubble reaches into the button it points at.
constexpr int kBubbleSpacing = 2;

const gfx::ImageSkia& Picture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

}  // namespace

ClassicBubbleBorder::ClassicBubbleBorder(Arrow arrow)
    : BubbleBorder(arrow, STANDARD_SHADOW) {
  set_rounded_corners(gfx::RoundedCornersF(kCornerRadius));
}

ClassicBubbleBorder::~ClassicBubbleBorder() = default;

gfx::Rect ClassicBubbleBorder::GetBounds(const gfx::Rect& anchor_rect,
                                         const gfx::Size& contents_size) const {
  const gfx::Insets insets = GetInsets();
  const int width = contents_size.width() + insets.width();
  const int height = contents_size.height() + insets.height();

  // The tip of the arrow goes to the middle of the button.
  int x = anchor_rect.x() + anchor_rect.width() / 2;
  x += is_arrow_on_left(arrow()) ? -kArrowXOffset : kArrowXOffset - width + 1;
  const int y =
      is_arrow_on_top(arrow())
          ? anchor_rect.bottom() -
                (Picture(IDR_BUBBLE_T_ARROW).height() - kBubbleSpacing)
          : anchor_rect.y() +
                (Picture(IDR_BUBBLE_B_ARROW).height() - kBubbleSpacing) -
                height;
  return gfx::Rect(x, y, width, height);
}

gfx::Insets ClassicBubbleBorder::GetInsets() const {
  int top = Picture(IDR_BUBBLE_T).height();
  int bottom = Picture(IDR_BUBBLE_B).height();
  if (is_arrow_on_top(arrow())) {
    top = std::max(top, Picture(IDR_BUBBLE_T_ARROW).height());
  } else {
    bottom = std::max(bottom, Picture(IDR_BUBBLE_B_ARROW).height());
  }
  return gfx::Insets::TLBR(top, Picture(IDR_BUBBLE_L).width(), bottom,
                           Picture(IDR_BUBBLE_R).width());
}

gfx::Size ClassicBubbleBorder::GetMinimumSize() const {
  return gfx::Size(4 * kArrowXOffset, 4 * kArrowXOffset);
}

void ClassicBubbleBorder::Paint(const views::View& view, gfx::Canvas* canvas) {
  // The white inside is a views::BubbleBackground, painted before this.
  const gfx::ImageSkia& top_left = Picture(IDR_BUBBLE_TL);
  const gfx::ImageSkia& top = Picture(IDR_BUBBLE_T);
  const gfx::ImageSkia& top_right = Picture(IDR_BUBBLE_TR);
  const gfx::ImageSkia& right = Picture(IDR_BUBBLE_R);
  const gfx::ImageSkia& bottom_right = Picture(IDR_BUBBLE_BR);
  const gfx::ImageSkia& bottom = Picture(IDR_BUBBLE_B);
  const gfx::ImageSkia& bottom_left = Picture(IDR_BUBBLE_BL);
  const gfx::ImageSkia& left = Picture(IDR_BUBBLE_L);

  const gfx::Insets insets = GetInsets();
  const int width = view.width();
  // The first row of the line at the top, and the row after the one at the
  // bottom. The arrow sticks out from there.
  const int border_top = insets.top() - top.height();
  const int border_bottom = view.height() - insets.bottom() + bottom.height();

  // Corners.
  canvas->DrawImageInt(top_left, 0, border_top);
  canvas->DrawImageInt(top_right, width - top_right.width(), border_top);
  canvas->DrawImageInt(bottom_right, width - bottom_right.width(),
                       border_bottom - bottom_right.height());
  canvas->DrawImageInt(bottom_left, 0, border_bottom - bottom_left.height());

  // Sides.
  const int left_y = border_top + top_left.height();
  canvas->TileImageInt(left, 0, left_y, left.width(),
                       border_bottom - bottom_left.height() - left_y);
  const int right_y = border_top + top_right.height();
  canvas->TileImageInt(right, width - right.width(), right_y, right.width(),
                       border_bottom - bottom_right.height() - right_y);

  // The edge with the arrow is drawn in two parts, left and right of it.
  const bool arrow_on_top = is_arrow_on_top(arrow());
  const gfx::ImageSkia& arrow_picture =
      Picture(arrow_on_top ? IDR_BUBBLE_T_ARROW : IDR_BUBBLE_B_ARROW);
  const int arrow_center =
      is_arrow_on_left(arrow()) ? kArrowXOffset : width - kArrowXOffset - 1;
  const int arrow_x = arrow_center - arrow_picture.width() / 2;
  const int arrow_right = arrow_x + arrow_picture.width();
  auto paint_edge = [&](const gfx::ImageSkia& edge, int y, int from, int to,
                        bool has_arrow) {
    if (!has_arrow) {
      canvas->TileImageInt(edge, from, y, to - from, edge.height());
      return;
    }
    canvas->TileImageInt(edge, from, y, arrow_x - from, edge.height());
    canvas->TileImageInt(edge, arrow_right, y, to - arrow_right, edge.height());
  };
  paint_edge(top, border_top, top_left.width(), width - top_right.width(),
             arrow_on_top);
  paint_edge(bottom, border_bottom - bottom.height(), bottom_left.width(),
             width - bottom_right.width(), !arrow_on_top);

  // The inside of the arrow, then its outline.
  const int base_y =
      arrow_on_top ? insets.top() : view.height() - insets.bottom();
  const int tip_y =
      base_y + (arrow_on_top ? -kArrowInteriorHeight : kArrowInteriorHeight);
  SkPathBuilder path;
  path.moveTo(arrow_center - kArrowInteriorHeight, base_y);
  path.lineTo(arrow_center, tip_y);
  path.lineTo(arrow_center + kArrowInteriorHeight, base_y);
  path.close();
  cc::PaintFlags flags;
  flags.setStyle(cc::PaintFlags::kFill_Style);
  flags.setColor(color().ResolveToSkColor(view.GetColorProvider()));
  canvas->DrawPath(path.detach(), flags);
  canvas->DrawImageInt(
      arrow_picture, arrow_x,
      arrow_on_top ? insets.top() - arrow_picture.height() : base_y);
}
