// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_BOOKMARKS_CLASSIC_BUBBLE_BORDER_H_
#define CHROME_BROWSER_UI_VIEWS_BOOKMARKS_CLASSIC_BUBBLE_BORDER_H_

#include "ui/views/bubble/bubble_border.h"

// The frame of Chrome 5's bubbles: a thin line with a small shadow and an arrow
// that points at a button. Chrome 5: BubbleBorder.
//
// 156 has a class with the same name, and everything that shows a bubble talks
// to that one. So this inherits from it and only answers the questions that
// matter for the looks: how big, where, and how to draw.
class ClassicBubbleBorder : public views::BubbleBorder {
 public:
  explicit ClassicBubbleBorder(Arrow arrow);
  ~ClassicBubbleBorder() override;

  // views::BubbleBorder:
  gfx::Rect GetBounds(const gfx::Rect& anchor_rect,
                      const gfx::Size& contents_size) const override;
  void Paint(const views::View& view, gfx::Canvas* canvas) override;
  gfx::Insets GetInsets() const override;
  gfx::Size GetMinimumSize() const override;
};

#endif  // CHROME_BROWSER_UI_VIEWS_BOOKMARKS_CLASSIC_BUBBLE_BORDER_H_
