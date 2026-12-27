// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_CLASSIC_ERA_THEME_PICTURES_H_
#define CHROME_BROWSER_UI_CLASSIC_ERA_THEME_PICTURES_H_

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

// Same, for Chrome 5's new tab button. It's never recolored and gets what's
// behind the window's buttons.
gfx::ImageSkia GetNewTabButtonPicture(const views::View& view, int id);

}  // namespace classic

#endif  // CHROME_BROWSER_UI_CLASSIC_ERA_THEME_PICTURES_H_
