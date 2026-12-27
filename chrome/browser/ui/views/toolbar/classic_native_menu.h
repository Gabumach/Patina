// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_NATIVE_MENU_H_
#define CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_NATIVE_MENU_H_

namespace gfx {
class Point;
}
namespace ui {
class MenuModel;
}
namespace views {
class MenuButtonController;
}

// Shows `model` as one of Windows' own menus, below the button of
// `controller`, with its right side at `top_right` (in screen coordinates).
// The button stays pressed until the menu closes.
//
// Chrome 5: views::Menu2 and NativeMenuWin. 156's menus only look like menus:
// they are windows it draws itself.
//
// Returns when the menu is closed. The chosen item runs a moment later, when
// nothing from the menu is left.
void RunClassicNativeMenu(views::MenuButtonController* controller,
                          ui::MenuModel* model,
                          const gfx::Point& top_right);

#endif  // CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_NATIVE_MENU_H_
