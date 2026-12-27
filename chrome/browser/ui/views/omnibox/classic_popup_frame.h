// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_OMNIBOX_CLASSIC_POPUP_FRAME_H_
#define CHROME_BROWSER_UI_VIEWS_OMNIBOX_CLASSIC_POPUP_FRAME_H_

#include "base/memory/raw_ptr.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/views/view.h"

// The frame around Chrome 5's suggestion list: a thin line with rounded corners
// and a small shadow, made of eight pictures (Chrome 5: BubbleBorder). The list
// inside is slightly see-through.
//
// Takes the place of 156's RoundedOmniboxResultsFrame, whose window lies over
// the address bar and has a hole for it. This one starts below the bar.
class ClassicPopupFrame : public views::View {
  METADATA_HEADER(ClassicPopupFrame, views::View)

 public:
  // `contents` is the list. It stays owned by the address bar.
  explicit ClassicPopupFrame(views::View* contents);
  ~ClassicPopupFrame() override;

  // The room the pictures take on each side. Chrome 5:
  // BubbleBorder::GetInsets()
  static gfx::Insets GetFrameInsets();

  // views::View:
  void Layout(PassKey) override;

 private:
  raw_ptr<views::View> contents_;
  raw_ptr<views::View> contents_host_;
  raw_ptr<views::View> border_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_OMNIBOX_CLASSIC_POPUP_FRAME_H_
