// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_FRAME_CLASSIC_TITLE_LOGO_H_
#define CHROME_BROWSER_UI_VIEWS_FRAME_CLASSIC_TITLE_LOGO_H_

#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"
#include "ui/views/view_tracker.h"

class BrowserView;

namespace classic {

// Chrome 1 to 4: "Google", left of the window's buttons (the "distributor
// logo"). Only there if the era has a picture for it,
// classic_titlebar_logo.png, and the browser is called Chrome.
// classic_titlebar_logo_light.png is for frames that aren't Windows' own.
class TitleLogo : public views::View {
  METADATA_HEADER(TitleLogo, views::View)

 public:
  explicit TitleLogo(BrowserView* browser_view);
  ~TitleLogo() override;

  // The frame calls this when it puts everything in its place.
  void UpdatePlace(const gfx::Rect& caption_buttons);

  // views::View:
  void OnPaint(gfx::Canvas* canvas) override;

 private:
  int GetPictureId() const;

  views::ViewTracker browser_view_;
};

}  // namespace classic

#endif  // CHROME_BROWSER_UI_VIEWS_FRAME_CLASSIC_TITLE_LOGO_H_
