// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_VIEWS_WIN_CLASSIC_THEME_PART_H_
#define UI_VIEWS_WIN_CLASSIC_THEME_PART_H_

#include <memory>

#include "ui/views/controls/button/button.h"
#include "ui/views/views_export.h"

namespace gfx {
class Canvas;
class ImageSkia;
class Insets;
class Rect;
class Size;
}  // namespace gfx

namespace views {

class Background;
class Border;

// Lets Windows' visual style draw a part of one of its own controls, as Chrome
// 5 did for its menus (NativeTheme) and dialogs (it used the real controls).
// `theme_name` is the kind of control ("Button", "Menu"), `part` and `state`
// are from Windows' list in vssym32.h.
VIEWS_EXPORT void PaintClassicThemePart(gfx::Canvas* canvas,
                                        const gfx::Rect& rect,
                                        const wchar_t* theme_name,
                                        int part,
                                        int state);

// The same, as a picture.
VIEWS_EXPORT gfx::ImageSkia CreateClassicThemePartImage(
    const gfx::Size& size,
    float scale,
    const wchar_t* theme_name,
    int part,
    int state);

// Material Design 1: Chrome 66's MdTextButton. White with a gray line, or blue.
VIEWS_EXPORT void PaintFlatPushButton(gfx::Canvas* canvas,
                                      const View& view,
                                      Button::ButtonState state,
                                      bool is_blue);

// A push button of Windows without its text.
VIEWS_EXPORT void PaintClassicPushButton(gfx::Canvas* canvas,
                                         const gfx::Rect& rect,
                                         Button::ButtonState state,
                                         bool is_default);

// The same as the background of a button. It has the blue edge while it's
// focused or `is_default`, and then dots around the text.
VIEWS_EXPORT std::unique_ptr<Background> CreateClassicPushButtonBackground(
    bool is_default);

// The dots around what has the focus.
VIEWS_EXPORT void PaintClassicFocusRect(gfx::Canvas* canvas,
                                        const gfx::Rect& rect,
                                        SkColor color = SK_ColorBLACK);

// The box of a checkbox, or the circle of a radio button.
VIEWS_EXPORT gfx::ImageSkia CreateClassicCheckImage(float scale,
                                                    bool is_radio,
                                                    bool is_checked,
                                                    Button::ButtonState state);

// The edge of a text field. `extra_insets` are inside of it.
VIEWS_EXPORT std::unique_ptr<Border> CreateClassicTextfieldBorder(
    const gfx::Insets& extra_insets,
    bool is_invalid);

// A list to choose from, without the text.
VIEWS_EXPORT void PaintClassicCombobox(gfx::Canvas* canvas,
                                       const View& view,
                                       bool is_open);
inline constexpr int kClassicComboboxArrowWidth = 17;

}  // namespace views

#endif  // UI_VIEWS_WIN_CLASSIC_THEME_PART_H_
