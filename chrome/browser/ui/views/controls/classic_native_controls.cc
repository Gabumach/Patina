// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/controls/classic_native_controls.h"

#include <windows.h>

#include <vsstyle.h>
#include <vssym32.h>

#include <algorithm>
#include <utility>

#include "skia/ext/skia_utils_win.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/classic/classic_era.h"
#include "ui/color/color_id.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/controls/classic_ripple.h"
#include "ui/views/controls/focus_ring.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/win/classic_theme_part.h"

namespace {

// The edge and the inside of a text field.
class ClassicTextfieldBorder : public views::Border {
 public:
  ClassicTextfieldBorder() = default;

  void Paint(const views::View& view, gfx::Canvas* canvas) override {
    const int state = !view.GetEnabled()      ? EPSN_DISABLED
                      : view.HasFocus()       ? EPSN_FOCUSED
                      : view.IsMouseHovered() ? EPSN_HOT
                                              : EPSN_NORMAL;
    if (classic::Numbers().dialogs_are_flat) {
      canvas->DrawSolidFocusRect(gfx::RectF(view.GetLocalBounds()),
                                 view.HasFocus()
                                     ? SkColorSetRGB(0x42, 0x85, 0xF4)
                                     : SkColorSetRGB(0xC8, 0xC8, 0xC8),
                                 /*thickness=*/1);
      return;
    }
    // Only the 1 px edge: the text is already there.
    gfx::Canvas* const c = canvas;
    c->Save();
    c->ClipRect(gfx::Rect(1, 1, view.width() - 2, view.height() - 2),
                SkClipOp::kDifference);
    views::PaintClassicThemePart(c, view.GetLocalBounds(), L"Edit",
                                 EP_EDITBORDER_NOSCROLL, state);
    c->Restore();
  }
  gfx::Insets GetInsets() const override { return gfx::Insets::VH(3, 4); }
  gfx::Size GetMinimumSize() const override { return gfx::Size(8, 6); }
};

}  // namespace

void PaintClassicNativeButton(gfx::Canvas* canvas,
                              const gfx::Rect& bounds,
                              views::Button::ButtonState button_state,
                              bool is_default) {
  int state = is_default ? PBS_DEFAULTED : PBS_NORMAL;
  switch (button_state) {
    case views::Button::STATE_DISABLED:
      state = PBS_DISABLED;
      break;
    case views::Button::STATE_PRESSED:
      state = PBS_PRESSED;
      break;
    case views::Button::STATE_HOVERED:
      state = PBS_HOT;
      break;
    default:
      break;
  }
  views::PaintClassicThemePart(canvas, bounds, L"Button", BP_PUSHBUTTON, state);
}

// ClassicNativeButton --------------------------------------------------------

ClassicNativeButton::ClassicNativeButton(PressedCallback callback,
                                         const std::u16string& text,
                                         bool is_default)
    : LabelButton(std::move(callback), text), is_default_button_(is_default) {
  views::InstallClassicRipple(this, views::ClassicRippleKind::kTextButton,
                              ui::kColorDialogBackground);
  views::FocusRing::Remove(this);
  SetFocusBehavior(FocusBehavior::ALWAYS);
  SetHorizontalAlignment(gfx::ALIGN_CENTER);
  SetEnabledTextColors(skia::COLORREFToSkColor(::GetSysColor(COLOR_BTNTEXT)));
  SetTextColor(STATE_DISABLED,
               skia::COLORREFToSkColor(::GetSysColor(COLOR_GRAYTEXT)));
  if (classic::Numbers().default_button_is_blue && !is_default) {
    // Chrome 66, like MdTextButton.
    SetEnabledTextColors(SkColorSetRGB(0x5A, 0x5A, 0x5A));
  }
  if (classic::Numbers().dialogs_are_flat && is_default) {
    if (classic::Numbers().default_button_is_blue) {
      SetEnabledTextColors(SK_ColorWHITE);
    } else {
      label()->SetFontList(
          label()->font_list().DeriveWithWeight(gfx::Font::Weight::BOLD));
    }
  }
  SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(3, 10)));
}

ClassicNativeButton::~ClassicNativeButton() = default;

gfx::Size ClassicNativeButton::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  // Windows' smallest button, 50 x 14 "dialog units" (kMinWidthDLUs and
  // kMinHeightDLUs), in Segoe UI.
  gfx::Size size = LabelButton::CalculatePreferredSize(available_size);
  if (!ignore_minimum_size_) {
    size.SetToMax(gfx::Size(87, 26));
  }
  return size;
}

void ClassicNativeButton::SetIgnoreMinimumSize() {
  ignore_minimum_size_ = true;
  // What Windows says is ideal for a button: 23 px high with the normal font.
  SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(4, 12)));
  PreferredSizeChanged();
}

void ClassicNativeButton::PaintButtonContents(gfx::Canvas* canvas) {
  if (classic::Numbers().dialogs_are_flat) {
    views::PaintFlatPushButton(canvas, *this, GetState(), is_default_button_);
    return;
  }
  PaintClassicNativeButton(canvas, GetLocalBounds(), GetState(),
                           HasFocus() || is_default_button_);
}

void ClassicNativeButton::OnFocus() {
  LabelButton::OnFocus();
  SchedulePaint();
}

void ClassicNativeButton::OnBlur() {
  LabelButton::OnBlur();
  SchedulePaint();
}

BEGIN_METADATA(ClassicNativeButton)
END_METADATA

// ClassicNativeCombobox ------------------------------------------------------

ClassicNativeCombobox::ClassicNativeCombobox(
    std::unique_ptr<ui::ComboboxModel> model)
    : Combobox(std::move(model)) {
  views::FocusRing::Remove(this);
  // A transparent button on top gets the mouse. This lets us hear about it too.
  SetNotifyEnterExitOnChild(true);
}

ClassicNativeCombobox::~ClassicNativeCombobox() = default;

gfx::Size ClassicNativeCombobox::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  gfx::Size size = Combobox::CalculatePreferredSize(available_size);
  size.set_height(GetFontList().GetHeight() + 7);
  return size;
}

void ClassicNativeCombobox::OnPaint(gfx::Canvas* canvas) {
  const gfx::Rect button = GetLocalBounds();
  const int state = !GetEnabled()      ? CBRO_DISABLED
                    : IsMenuRunning()  ? CBRO_PRESSED
                    : IsMouseHovered() ? CBRO_HOT
                                       : CBRO_NORMAL;
  constexpr int kArrowWidth = 17;
  gfx::Rect arrow = GetLocalBounds();
  arrow.set_x(arrow.right() - kArrowWidth);
  arrow.set_width(kArrowWidth);
  if (classic::Numbers().dialogs_are_flat) {
    views::PaintFlatPushButton(canvas, *this,
                               GetEnabled() ? views::Button::STATE_NORMAL
                                            : views::Button::STATE_DISABLED,
                               /*is_blue=*/false);
  } else {
    views::PaintClassicThemePart(canvas, button, L"Combobox", CP_READONLY,
                                 state);
  }
  views::PaintClassicThemePart(canvas, GetMirroredRect(arrow), L"Combobox",
                               CP_DROPDOWNBUTTONRIGHT, CBXSR_NORMAL);

  if (!GetSelectedIndex() || !GetModel()) {
    return;
  }
  gfx::Rect text = GetLocalBounds();
  text.Inset(gfx::Insets::TLBR(0, 4, 0, kArrowWidth + 2));
  canvas->DrawStringRectWithFlags(
      GetModel()->GetItemAt(*GetSelectedIndex()), GetFontList(),
      skia::COLORREFToSkColor(
          ::GetSysColor(GetEnabled() ? COLOR_BTNTEXT : COLOR_GRAYTEXT)),
      GetMirroredRect(text), gfx::Canvas::DefaultCanvasTextAlignment());
}

void ClassicNativeCombobox::OnMouseEntered(const ui::MouseEvent& event) {
  SchedulePaint();
}

void ClassicNativeCombobox::OnMouseExited(const ui::MouseEvent& event) {
  SchedulePaint();
}

BEGIN_METADATA(ClassicNativeCombobox)
END_METADATA

// ----------------------------------------------------------------------------

void MakeClassicTextfield(views::Textfield* textfield) {
  views::FocusRing::Remove(textfield);
  textfield->SetBackgroundColor(SK_ColorWHITE);
  textfield->SetBackground(views::CreateSolidBackground(SK_ColorWHITE));
  textfield->SetBorder(std::make_unique<ClassicTextfieldBorder>());
  // Chrome 5: the height of the text and little more. 156 makes them 36 px.
  textfield->SetPreferredSize(
      gfx::Size(textfield->GetPreferredSize({}).width(),
                textfield->GetFontList().GetHeight() + 5));
}
