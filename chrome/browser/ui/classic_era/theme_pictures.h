// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_CLASSIC_ERA_THEME_PICTURES_H_
#define CHROME_BROWSER_UI_CLASSIC_ERA_THEME_PICTURES_H_

namespace cc {
class PaintFlags;
}

namespace gfx {
class ImageSkia;
}

namespace views {
class View;
}

namespace classic {

// The picture `id`, recolored if the browser's theme wants that: "tints":
// {"buttons": [..]} in its manifest. Old Chromes did it for the toolbar's
// buttons and Chrome 5 also for the address bar's frame.
gfx::ImageSkia GetTintedPicture(const views::View& view, int id);

// Same, for a button of the toolbar. In Chrome 5 a theme can also paint what's
// behind the button, in the shape of the picture `mask_id`. 0: there's nothing.
gfx::ImageSkia GetToolbarButtonPicture(const views::View& view,
                                       int id,
                                       int mask_id);

// `view` is in Chrome 66's dark incognito window.
bool IsDarkWindow(const views::View& view);

// The icon `id`, in one light color if `view` is in Chrome 66's dark incognito
// window.
gfx::ImageSkia GetWindowIcon(const views::View& view, int id);

// For painting a light picture in such a window: what's white in it gets the
// address bar's color. False: it's not that window, paint as always.
bool GetDarkWindowFlags(const views::View& view, cc::PaintFlags* flags);

// Same, for Chrome 5's new tab button. It's never recolored and gets what's
// behind the window's buttons.
gfx::ImageSkia GetNewTabButtonPicture(const views::View& view, int id);

}  // namespace classic

#endif  // CHROME_BROWSER_UI_CLASSIC_ERA_THEME_PICTURES_H_
