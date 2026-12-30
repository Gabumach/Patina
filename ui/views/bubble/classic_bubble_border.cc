// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/views/bubble/classic_bubble_border.h"

#include <algorithm>
#include <array>

#include "cc/paint/paint_flags.h"
#include "third_party/skia/include/core/SkPath.h"
#include "third_party/skia/include/core/SkPoint.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/resources/grit/ui_resources.h"
#include "ui/views/view.h"

namespace views {

namespace {

const gfx::ImageSkia& GetPicture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

int Width(int id) {
  return GetPicture(id).width();
}

int Height(int id) {
  return GetPicture(id).height();
}

// The biggest corner and half an arrow: closer to the end of a side, the arrow
// would be over the corner.
int GetSmallestTipPosition() {
  const int across = std::max(Width(IDR_CLASSIC_BUBBLE_TOP_LEFT),
                              Width(IDR_CLASSIC_BUBBLE_BOTTOM_LEFT)) +
                     Width(IDR_CLASSIC_BUBBLE_ARROW_TOP) / 2;
  const int down = std::max(Height(IDR_CLASSIC_BUBBLE_TOP_LEFT),
                            Height(IDR_CLASSIC_BUBBLE_BOTTOM_LEFT)) +
                   Height(IDR_CLASSIC_BUBBLE_ARROW_LEFT) / 2;
  return std::max(across, down);
}

}  // namespace

ClassicBubbleBorder::ClassicBubbleBorder(Arrow arrow)
    : BubbleBorder(arrow, STANDARD_SHADOW) {}

ClassicBubbleBorder::~ClassicBubbleBorder() = default;

// static
int ClassicBubbleBorder::GetCornerRadius() {
  return classic::Numbers().bubble_corner_radius;
}

gfx::Rect ClassicBubbleBorder::GetBounds(const gfx::Rect& anchor_rect,
                                         const gfx::Size& contents_size) const {
  gfx::Size size = contents_size;
  size.Enlarge(GetInsets().width(), GetInsets().height());
  // Room for the arrow and the corners.
  if (has_arrow(arrow())) {
    size.SetToMax(IsArrowAboveOrBelow()
                      ? gfx::Size(2 * GetSmallestTipPosition(), 0)
                      : gfx::Size(0, 2 * GetSmallestTipPosition()));
  }
  gfx::Rect bounds(size);

  if (!has_arrow(arrow())) {
    bounds.Offset(anchor_rect.CenterPoint().x() - size.width() / 2,
                  arrow() == FLOAT
                      ? anchor_rect.CenterPoint().y() - size.height() / 2
                      : anchor_rect.bottom());
    return bounds;
  }

  // The tip is over the edge of the anchor by this much. There's also room for
  // the shadow in the picture of the arrow.
  // Without the arrow there's less of that room.
  const int overlap =
      classic::Numbers().bubble_overlap -
      (has_no_arrow_ ? Height(IDR_CLASSIC_BUBBLE_ARROW_TOP) -
                           Height(IDR_CLASSIC_BUBBLE_TOP)
                     : 0);
  // 156 moves the bubble by `arrow_offset()` so that it stays on the screen,
  // GetTipPosition() moves the arrow the other way.
  const int tip = GetTipPosition(size);
  if (IsArrowAboveOrBelow()) {
    // The whole address bar: at its end, where the icon would be.
    constexpr int kWideAnchor = 100;
    constexpr int kFromEnd = 14;
    int point = anchor_rect.CenterPoint().x();
    if (anchor_rect.width() > kWideAnchor && !(int{arrow()} & CENTER)) {
      point = (int{arrow()} & RIGHT) ? anchor_rect.right() - kFromEnd
                                     : anchor_rect.x() + kFromEnd;
    }
    bounds.set_x(point - tip);
    bounds.set_y((int{arrow()} & BOTTOM)
                     ? anchor_rect.y() + overlap - size.height()
                     : anchor_rect.bottom() - overlap);
  } else {
    bounds.set_x((int{arrow()} & RIGHT)
                     ? anchor_rect.x() + overlap - size.width()
                     : anchor_rect.right() - overlap);
    bounds.set_y(anchor_rect.CenterPoint().y() - tip);
  }
  return bounds;
}

gfx::Insets ClassicBubbleBorder::GetInsets() const {
  auto insets = gfx::Insets::TLBR(
      Height(IDR_CLASSIC_BUBBLE_TOP), Width(IDR_CLASSIC_BUBBLE_LEFT),
      Height(IDR_CLASSIC_BUBBLE_BOTTOM), Width(IDR_CLASSIC_BUBBLE_RIGHT));
  if (!ShowsArrow()) {
    return insets;
  }
  if (IsArrowAboveOrBelow()) {
    if (int{arrow()} & BOTTOM) {
      insets.set_bottom(
          std::max(insets.bottom(), Height(IDR_CLASSIC_BUBBLE_ARROW_BOTTOM)));
    } else {
      insets.set_top(
          std::max(insets.top(), Height(IDR_CLASSIC_BUBBLE_ARROW_TOP)));
    }
  } else if (int{arrow()} & RIGHT) {
    insets.set_right(
        std::max(insets.right(), Width(IDR_CLASSIC_BUBBLE_ARROW_RIGHT)));
  } else {
    insets.set_left(
        std::max(insets.left(), Width(IDR_CLASSIC_BUBBLE_ARROW_LEFT)));
  }
  return insets;
}

gfx::Size ClassicBubbleBorder::GetMinimumSize() const {
  const int smallest = 2 * GetSmallestTipPosition() + 1;
  return gfx::Size(smallest,
                   IsArrowAboveOrBelow() ? GetInsets().height() : smallest);
}

void ClassicBubbleBorder::Paint(const View& view, gfx::Canvas* canvas) {
  // The insets are bigger than the pictures where the arrow is.
  const gfx::Insets insets = GetInsets();
  const gfx::Insets pictures = gfx::Insets::TLBR(
      Height(IDR_CLASSIC_BUBBLE_TOP), Width(IDR_CLASSIC_BUBBLE_LEFT),
      Height(IDR_CLASSIC_BUBBLE_BOTTOM), Width(IDR_CLASSIC_BUBBLE_RIGHT));
  gfx::Rect outside(view.size());
  outside.Inset(insets - pictures);
  gfx::Rect inside(view.size());
  inside.Inset(insets);

  const int tip = ShowsArrow() ? GetTipPosition(view.size()) : 0;
  int arrow_side = -1;
  if (ShowsArrow()) {
    arrow_side = IsArrowAboveOrBelow() ? (int{arrow()} & BOTTOM ? 2 : 0)
                                       : (int{arrow()} & RIGHT ? 1 : 3);

    // The arrow is only a line in the picture, this is what's inside it.
    const int height = classic::Numbers().bubble_arrow_height;
    std::array<SkPoint, 3> points;
    switch (arrow_side) {
      case 0:
        points = {SkPoint::Make(tip - height, inside.y()),
                  SkPoint::Make(tip, inside.y() - height),
                  SkPoint::Make(tip + height, inside.y())};
        break;
      case 1:
        points = {SkPoint::Make(inside.right(), tip - height),
                  SkPoint::Make(inside.right() + height, tip),
                  SkPoint::Make(inside.right(), tip + height)};
        break;
      case 2:
        points = {SkPoint::Make(tip - height, inside.bottom()),
                  SkPoint::Make(tip, inside.bottom() + height),
                  SkPoint::Make(tip + height, inside.bottom())};
        break;
      default:
        points = {SkPoint::Make(inside.x(), tip - height),
                  SkPoint::Make(inside.x() - height, tip),
                  SkPoint::Make(inside.x(), tip + height)};
        break;
    }
    cc::PaintFlags flags;
    flags.setColor(color().ResolveToSkColor(view.GetColorProvider()));
    flags.setStyle(cc::PaintFlags::kFill_Style);
    canvas->DrawPath(SkPath::Polygon(points, /*isClosed=*/true), flags);
  }

  const int left = outside.x() + Width(IDR_CLASSIC_BUBBLE_TOP_LEFT);
  const int right = outside.right() - Width(IDR_CLASSIC_BUBBLE_TOP_RIGHT);
  const int bottom_left = outside.x() + Width(IDR_CLASSIC_BUBBLE_BOTTOM_LEFT);
  const int bottom_right =
      outside.right() - Width(IDR_CLASSIC_BUBBLE_BOTTOM_RIGHT);
  const int top = outside.y() + Height(IDR_CLASSIC_BUBBLE_TOP_LEFT);
  const int bottom = outside.bottom() - Height(IDR_CLASSIC_BUBBLE_BOTTOM_LEFT);

  PaintEdge(canvas, gfx::Rect(left, outside.y(), right - left, pictures.top()),
            IDR_CLASSIC_BUBBLE_TOP,
            arrow_side == 0 ? IDR_CLASSIC_BUBBLE_ARROW_TOP : 0, tip);
  PaintEdge(canvas,
            gfx::Rect(inside.right(), top, pictures.right(), bottom - top),
            IDR_CLASSIC_BUBBLE_RIGHT,
            arrow_side == 1 ? IDR_CLASSIC_BUBBLE_ARROW_RIGHT : 0, tip);
  PaintEdge(canvas,
            gfx::Rect(bottom_left, inside.bottom(), bottom_right - bottom_left,
                      pictures.bottom()),
            IDR_CLASSIC_BUBBLE_BOTTOM,
            arrow_side == 2 ? IDR_CLASSIC_BUBBLE_ARROW_BOTTOM : 0, tip);
  PaintEdge(canvas, gfx::Rect(outside.x(), top, pictures.left(), bottom - top),
            IDR_CLASSIC_BUBBLE_LEFT,
            arrow_side == 3 ? IDR_CLASSIC_BUBBLE_ARROW_LEFT : 0, tip);

  canvas->DrawImageInt(GetPicture(IDR_CLASSIC_BUBBLE_TOP_LEFT), outside.x(),
                       outside.y());
  canvas->DrawImageInt(GetPicture(IDR_CLASSIC_BUBBLE_TOP_RIGHT), right,
                       outside.y());
  canvas->DrawImageInt(GetPicture(IDR_CLASSIC_BUBBLE_BOTTOM_LEFT), outside.x(),
                       bottom);
  canvas->DrawImageInt(GetPicture(IDR_CLASSIC_BUBBLE_BOTTOM_RIGHT),
                       bottom_right, bottom);
}

bool ClassicBubbleBorder::ShowsArrow() const {
  return has_arrow(arrow()) && !has_no_arrow_;
}

bool ClassicBubbleBorder::IsArrowAboveOrBelow() const {
  return is_arrow_on_horizontal(arrow());
}

int ClassicBubbleBorder::GetTipPosition(const gfx::Size& size) const {
  const bool horizontal = IsArrowAboveOrBelow();
  const int length = horizontal ? size.width() : size.height();
  const int smallest = GetSmallestTipPosition();
  int tip = smallest;
  if (is_arrow_at_center(arrow())) {
    tip = length / 2;
  } else if (int{arrow()} & (horizontal ? RIGHT : BOTTOM)) {
    tip = length - smallest - 1;
  }
  return std::clamp(tip + arrow_offset(), smallest,
                    std::max(smallest, length - smallest - 1));
}

void ClassicBubbleBorder::PaintEdge(gfx::Canvas* canvas,
                                    const gfx::Rect& edge,
                                    int edge_picture,
                                    int arrow_picture,
                                    int tip) {
  if (!arrow_picture) {
    canvas->TileImageInt(GetPicture(edge_picture), edge.x(), edge.y(),
                         edge.width(), edge.height());
    return;
  }

  const gfx::ImageSkia& arrow = GetPicture(arrow_picture);
  gfx::Rect before = edge;
  gfx::Rect after = edge;
  gfx::Point position;
  if (IsArrowAboveOrBelow()) {
    position.set_x(tip - arrow.width() / 2);
    // The base is on the inside: at the bottom of the top edge.
    position.set_y((int{BubbleBorder::arrow()} & BOTTOM)
                       ? edge.y()
                       : edge.bottom() - arrow.height());
    before.set_width(position.x() - edge.x());
    after.SetHorizontalBounds(position.x() + arrow.width(), edge.right());
  } else {
    position.set_x((int{BubbleBorder::arrow()} & RIGHT)
                       ? edge.x()
                       : edge.right() - arrow.width());
    position.set_y(tip - arrow.height() / 2);
    before.set_height(position.y() - edge.y());
    after.SetVerticalBounds(position.y() + arrow.height(), edge.bottom());
  }
  for (const gfx::Rect& rest : {before, after}) {
    canvas->TileImageInt(GetPicture(edge_picture), rest.x(), rest.y(),
                         rest.width(), rest.height());
  }
  canvas->DrawImageInt(arrow, position.x(), position.y());
}

}  // namespace views
