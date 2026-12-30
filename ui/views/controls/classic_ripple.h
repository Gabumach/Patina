// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_VIEWS_CONTROLS_CLASSIC_RIPPLE_H_
#define UI_VIEWS_CONTROLS_CLASSIC_RIPPLE_H_

#include "ui/color/color_id.h"
#include "ui/views/views_export.h"

namespace views {

class View;

// The ripple of Chrome 66 when a button is clicked. Older Chromes have none,
// only pictures: `has_ripples` in ui/classic/era_numbers.h.
enum class ClassicRippleKind {
  // A round spot that grows around the icon, a bit larger than the button.
  // What it looks like under the mouse is up to the button's pictures.
  kAroundIcon,
  // From the mouse over the whole button. Under the mouse, the button is gray.
  // On the bookmark bar.
  kBookmark,
  // The same for the icons in the address bar.
  kAddressBarIcon,
  // The same for the page icon at the left end of the address bar.
  kPageIcon,
  // From the mouse over the whole button, for buttons with a frame.
  kTextButton,
};

// Gives `host` this ripple in the eras that have it, and none in the others.
// It follows when the era is changed. `background` is what's behind the button:
// the ripple is gray on something light and white on something dark.
VIEWS_EXPORT void InstallClassicRipple(View* host,
                                       ClassicRippleKind kind,
                                       ui::ColorId background);

// Turns it on or off again, for example after the button was disabled.
VIEWS_EXPORT void UpdateClassicRipple(View* host);

// For a button that can't be clicked at the moment, but isn't disabled.
VIEWS_EXPORT void SetClassicRippleAllowed(View* host, bool allowed);

}  // namespace views

#endif  // UI_VIEWS_CONTROLS_CLASSIC_RIPPLE_H_
