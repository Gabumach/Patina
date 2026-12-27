// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_CLASSIC_CONSTRAINED_FRAME_H_
#define CHROME_BROWSER_UI_VIEWS_CLASSIC_CONSTRAINED_FRAME_H_

#include <memory>

#include "base/memory/raw_ptr.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/window/frame_view.h"

namespace views {
class FrameBackground;
class ImageButton;
}  // namespace views

// The frame around a window inside a tab, until Chrome 25
// (ConstrainedWindowFrameView). Its last user was the print window.
class ClassicConstrainedFrame : public views::FrameView {
  METADATA_HEADER(ClassicConstrainedFrame, views::FrameView)

 public:
  ClassicConstrainedFrame();
  ClassicConstrainedFrame(const ClassicConstrainedFrame&) = delete;
  ClassicConstrainedFrame& operator=(const ClassicConstrainedFrame&) = delete;
  ~ClassicConstrainedFrame() override;

  // views::FrameView:
  gfx::Rect GetBoundsForClientView() const override;
  gfx::Rect GetWindowBoundsForClientBounds(
      const gfx::Rect& client_bounds) const override;
  int NonClientHitTest(const gfx::Point& point) override;

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  void Layout(PassKey) override;
  void OnPaint(gfx::Canvas* canvas) override;

 private:
  std::unique_ptr<views::FrameBackground> frame_background_;
  raw_ptr<views::ImageButton> close_button_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_CLASSIC_CONSTRAINED_FRAME_H_
