// Copyright 2015 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_TABS_TAB_CLASSIC_LOADING_ICON_H_
#define CHROME_BROWSER_UI_VIEWS_TABS_TAB_CLASSIC_LOADING_ICON_H_

#include "base/time/time.h"

namespace gfx {
class Canvas;
class Rect;
}  // namespace gfx

namespace ui {
class ThemeProvider;
}

// What turns on a tab while a page loads, instead of the page's icon. Gray and
// backwards until the server answers, then blue and forwards.
//
// Chrome 5 to 40 had two strips of pictures, IDR_CLASSIC_THROBBER_WAITING and
// IDR_CLASSIC_THROBBER. After that it was a drawn arc that grows and shrinks.
// `tab_loading_icon` in ui/classic/era_numbers.h says which.
class ClassicLoadingIcon {
 public:
  // Whether the current era has one of these, and not today's.
  static bool IsUsed();

  // Draws it as it looks at `now`.
  void Paint(gfx::Canvas* canvas,
             const gfx::Rect& bounds,
             const ui::ThemeProvider& theme,
             bool waiting,
             base::TimeTicks now);

  // Nothing loads anymore: the next time starts from the beginning.
  void Reset();

 private:
  void PaintPictures(gfx::Canvas* canvas,
                     const gfx::Rect& bounds,
                     bool waiting,
                     base::TimeTicks now);
  void PaintArcs(gfx::Canvas* canvas,
                 const gfx::Rect& bounds,
                 const ui::ThemeProvider& theme,
                 bool waiting,
                 base::TimeTicks now);

  // When the current part, waiting or loading, began. Null: not yet.
  base::TimeTicks start_;
  bool waiting_ = false;
  // Pictures: the one this part began with, and the last one.
  int first_frame_ = 0;
  int frame_ = 0;
  // Arcs: how long it waited before it loaded.
  base::TimeDelta waited_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_TABS_TAB_CLASSIC_LOADING_ICON_H_
