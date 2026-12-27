// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_CONTROLS_CLASSIC_NATIVE_CONTROLS_H_
#define CHROME_BROWSER_UI_VIEWS_CONTROLS_CLASSIC_NATIVE_CONTROLS_H_

#include <memory>
#include <string>

#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/models/combobox_model.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/controls/combobox/combobox.h"

namespace gfx {
class Canvas;
class Rect;
}  // namespace gfx

namespace views {
class Textfield;
}

// In Chrome 5 the buttons, lists and text fields of a dialog were real Windows
// controls. 156 can't put those in its windows anymore, it draws everything
// itself. So these are 156's controls, but they let Windows' visual style draw
// them (DrawThemeBackground), and look like the real ones on any Windows.

// Paints a push button of Windows without its text.
void PaintClassicNativeButton(gfx::Canvas* canvas,
                              const gfx::Rect& bounds,
                              views::Button::ButtonState state,
                              bool is_default);

// Chrome 5: views::NativeButton.
class ClassicNativeButton : public views::LabelButton {
  METADATA_HEADER(ClassicNativeButton, views::LabelButton)

 public:
  ClassicNativeButton(PressedCallback callback,
                      const std::u16string& text,
                      bool is_default = false);
  ~ClassicNativeButton() override;

  // Only as big as its text needs, even if that's smaller than Windows' usual
  // smallest button. Chrome 5: set_ignore_minimum_size().
  void SetIgnoreMinimumSize();

  // views::LabelButton:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  void PaintButtonContents(gfx::Canvas* canvas) override;
  void OnFocus() override;
  void OnBlur() override;

 private:
  // The one that Enter presses. Windows gives it a blue edge.
  const bool is_default_button_;
  bool ignore_minimum_size_ = false;
};

// Chrome 5: views::Combobox.
class ClassicNativeCombobox : public views::Combobox {
  METADATA_HEADER(ClassicNativeCombobox, views::Combobox)

 public:
  explicit ClassicNativeCombobox(std::unique_ptr<ui::ComboboxModel> model);
  ~ClassicNativeCombobox() override;

  // views::Combobox:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  void OnPaint(gfx::Canvas* canvas) override;
  void OnMouseEntered(const ui::MouseEvent& event) override;
  void OnMouseExited(const ui::MouseEvent& event) override;
};

// Chrome 5: views::Textfield. This one only needs another border, so it
// changes a normal text field.
void MakeClassicTextfield(views::Textfield* textfield);

#endif  // CHROME_BROWSER_UI_VIEWS_CONTROLS_CLASSIC_NATIVE_CONTROLS_H_
