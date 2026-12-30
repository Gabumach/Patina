// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_VIEWS_BUBBLE_CLASSIC_BUBBLE_BORDER_H_
#define UI_VIEWS_BUBBLE_CLASSIC_BUBBLE_BORDER_H_

#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"
#include "ui/views/bubble/bubble_border.h"

namespace gfx {
class Canvas;
class ImageSkia;
}  // namespace gfx

namespace views {

// The border of old bubbles, made of pictures: a line, a shadow and an arrow
// whose tip is at what the bubble is about.
//
// Chrome 5: bubble_border.cc, thin and with the arrow only above and below.
// Chrome 25: the same class, a wider shadow and also arrows at the sides.
class ClassicBubbleBorder : public BubbleBorder {
 public:
  explicit ClassicBubbleBorder(Arrow arrow);
  ~ClassicBubbleBorder() override;

  static int GetCornerRadius();

  // A bubble without an arrow, but at the same place.
  void set_has_no_arrow() { has_no_arrow_ = true; }

  // BubbleBorder:
  gfx::Rect GetBounds(const gfx::Rect& anchor_rect,
                      const gfx::Size& contents_size) const override;
  void Paint(const View& view, gfx::Canvas* canvas) override;
  gfx::Insets GetInsets() const override;
  gfx::Size GetMinimumSize() const override;

 private:
  bool ShowsArrow() const;
  bool IsArrowAboveOrBelow() const;

  // Where the tip is, from the left or the top of a border of this size.
  int GetTipPosition(const gfx::Size& size) const;

  // One side, with the arrow in it if it's there.
  void PaintEdge(gfx::Canvas* canvas,
                 const gfx::Rect& edge,
                 int edge_picture,
                 int arrow_picture,
                 int tip);

  bool has_no_arrow_ = false;
};

}  // namespace views

#endif  // UI_VIEWS_BUBBLE_CLASSIC_BUBBLE_BORDER_H_
