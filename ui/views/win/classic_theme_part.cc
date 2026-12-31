// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/views/win/classic_theme_part.h"

#include <windows.h>

#include <uxtheme.h>
#include <vsstyle.h>
#include <vssym32.h>

#include "base/win/scoped_gdi_object.h"
#include "base/win/scoped_hdc.h"
#include "base/win/scoped_select_object.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "third_party/skia/include/core/SkPixmap.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/image/image_skia_rep.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/view.h"
#include "ui/views/view_class_properties.h"

namespace views {

namespace {

class ClassicPushButtonBackground : public Background {
 public:
  // The color is only for those who ask if it's opaque.
  explicit ClassicPushButtonBackground(bool is_default)
      : is_default_(is_default) {
    set_color(SkColorSetRGB(0xF0, 0xF0, 0xF0));
  }

  void Paint(gfx::Canvas* canvas, View* view) const override {
    const gfx::Rect rect = view->GetLocalBounds();
    const bool focused = view->HasFocus();
    if (classic::Numbers().dialogs_are_flat) {
      PaintFlatPushButton(canvas, *view, static_cast<Button*>(view)->GetState(),
                          is_default_);
      return;
    }
    PaintClassicPushButton(canvas, rect, static_cast<Button*>(view)->GetState(),
                           is_default_ || focused);
    if (focused) {
      gfx::Rect dots = rect;
      dots.Inset(3);
      PaintClassicFocusRect(canvas, dots);
    }
  }

 private:
  const bool is_default_;
};

class ClassicTextfieldBorder : public Border {
 public:
  ClassicTextfieldBorder(const gfx::Insets& extra_insets, bool is_invalid)
      : insets_(gfx::Insets::VH(3, 4) + extra_insets),
        is_invalid_(is_invalid) {}

  void Paint(const View& view, gfx::Canvas* canvas) override {
    if (is_invalid_) {
      canvas->DrawSolidFocusRect(gfx::RectF(view.GetLocalBounds()), SK_ColorRED,
                                 /*thickness=*/1);
      return;
    }
    if (classic::Numbers().dialogs_are_flat) {
      canvas->DrawSolidFocusRect(gfx::RectF(view.GetLocalBounds()),
                                 view.HasFocus()
                                     ? SkColorSetRGB(0x42, 0x85, 0xF4)
                                     : SkColorSetRGB(0xC8, 0xC8, 0xC8),
                                 /*thickness=*/1);
      return;
    }
    const int state = !view.GetEnabled()      ? EPSN_DISABLED
                      : view.HasFocus()       ? EPSN_FOCUSED
                      : view.IsMouseHovered() ? EPSN_HOT
                                              : EPSN_NORMAL;
    // Only the 1 px edge: the text is already there.
    canvas->Save();
    canvas->ClipRect(gfx::Rect(1, 1, view.width() - 2, view.height() - 2),
                     SkClipOp::kDifference);
    PaintClassicThemePart(canvas, view.GetLocalBounds(), L"Edit",
                          EP_EDITBORDER_NOSCROLL, state);
    canvas->Restore();
  }
  gfx::Insets GetInsets() const override { return insets_; }
  gfx::Size GetMinimumSize() const override { return gfx::Size(8, 6); }

 private:
  const gfx::Insets insets_;
  const bool is_invalid_;
};

}  // namespace

void PaintFlatPushButton(gfx::Canvas* canvas,
                         const View& view,
                         Button::ButtonState state,
                         bool is_default) {
  const bool is_blue =
      view.GetProperty(kIsClassicBlueButtonKey) ||
      (is_default && classic::Numbers().default_button_is_blue);
  const bool disabled = state == Button::STATE_DISABLED;
  gfx::RectF rect(view.GetLocalBounds());
  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  auto paint = [&](SkColor color) {
    constexpr float kRadius = 3;
    flags.setColor(color);
    canvas->DrawRoundRect(rect, kRadius, flags);
  };
  if (view.HasFocus()) {
    paint(SkColorSetARGB(0x66, 0x42, 0x85, 0xF4));
    rect.Inset(1);
  }
  const SkColor fill = !is_blue   ? SK_ColorWHITE
                       : disabled ? SkColorSetRGB(0xE0, 0xE0, 0xE0)
                                  : SkColorSetRGB(0x42, 0x85, 0xF4);
  if (!is_blue) {
    paint(SkColorSetRGB(0xD0, 0xD0, 0xD0));
    rect.Inset(1);
  }
  paint(fill);
  if (state == Button::STATE_HOVERED) {
    paint(SkColorSetA(SK_ColorBLACK, 0x0D));
  } else if (state == Button::STATE_PRESSED) {
    paint(SkColorSetA(SK_ColorBLACK, 0x1F));
  }
}

gfx::ImageSkia CreateClassicThemePartImage(const gfx::Size& dip_size,
                                           float scale,
                                           const wchar_t* theme_name,
                                           int part,
                                           int state) {
  // Windows draws in its own kind of bitmap, so make one, let it draw, and copy
  // the result. On a scaled screen it has to be bigger.
  const gfx::Size size = gfx::ScaleToCeiledSize(dip_size, scale);
  if (size.IsEmpty()) {
    return gfx::ImageSkia();
  }

  base::win::ScopedCreateDC dc(::CreateCompatibleDC(nullptr));
  BITMAPINFO info = {};
  info.bmiHeader.biSize = sizeof(info.bmiHeader);
  info.bmiHeader.biWidth = size.width();
  info.bmiHeader.biHeight = -size.height();  // Negative: the top row is first.
  info.bmiHeader.biPlanes = 1;
  info.bmiHeader.biBitCount = 32;
  info.bmiHeader.biCompression = BI_RGB;
  void* bits = nullptr;
  base::win::ScopedGDIObject<HBITMAP> bitmap(
      ::CreateDIBSection(dc.Get(), &info, DIB_RGB_COLORS, &bits, nullptr, 0));
  if (!bitmap.is_valid()) {
    return gfx::ImageSkia();
  }
  base::win::ScopedSelectObject select(dc.Get(), bitmap.get());

  RECT bounds = {0, 0, size.width(), size.height()};
  bool has_alpha = true;
  if (HTHEME theme = ::OpenThemeData(nullptr, theme_name)) {
    ::DrawThemeBackground(theme, dc.Get(), part, state, &bounds, nullptr);
    ::CloseThemeData(theme);
  } else {
    // Visual styles are off ("Windows Classic").
    has_alpha = false;
    ::FillRect(dc.Get(), &bounds, ::GetSysColorBrush(COLOR_BTNFACE));
    ::DrawEdge(dc.Get(), &bounds,
               state == PBS_PRESSED ? EDGE_SUNKEN : EDGE_RAISED, BF_RECT);
  }
  ::GdiFlush();

  SkBitmap result;
  const SkImageInfo sk_info =
      SkImageInfo::Make(size.width(), size.height(), kN32_SkColorType,
                        has_alpha ? kPremul_SkAlphaType : kOpaque_SkAlphaType);
  if (!result.tryAllocPixels(sk_info) ||
      !result.writePixels(SkPixmap(sk_info, bits, sk_info.minRowBytes()))) {
    return gfx::ImageSkia();
  }
  return gfx::ImageSkia(gfx::ImageSkiaRep(result, scale));
}

void PaintClassicThemePart(gfx::Canvas* canvas,
                           const gfx::Rect& rect,
                           const wchar_t* theme_name,
                           int part,
                           int state) {
  const gfx::ImageSkia image = CreateClassicThemePartImage(
      rect.size(), canvas->image_scale(), theme_name, part, state);
  if (!image.isNull()) {
    canvas->DrawImageInt(image, rect.x(), rect.y());
  }
}

void PaintClassicPushButton(gfx::Canvas* canvas,
                            const gfx::Rect& rect,
                            Button::ButtonState button_state,
                            bool is_default) {
  int state = is_default ? PBS_DEFAULTED : PBS_NORMAL;
  switch (button_state) {
    case Button::STATE_DISABLED:
      state = PBS_DISABLED;
      break;
    case Button::STATE_PRESSED:
      state = PBS_PRESSED;
      break;
    case Button::STATE_HOVERED:
      state = PBS_HOT;
      break;
    default:
      break;
  }
  PaintClassicThemePart(canvas, rect, L"Button", BP_PUSHBUTTON, state);
}

std::unique_ptr<Background> CreateClassicPushButtonBackground(bool is_default) {
  return std::make_unique<ClassicPushButtonBackground>(is_default);
}

void PaintClassicFocusRect(gfx::Canvas* canvas,
                           const gfx::Rect& rect,
                           SkColor color) {
  const auto dot = [&](int x, int y) {
    if ((x + y) % 2) {
      canvas->FillRect(gfx::Rect(x, y, 1, 1), color);
    }
  };
  for (int x = rect.x(); x < rect.right(); ++x) {
    dot(x, rect.y());
    dot(x, rect.bottom() - 1);
  }
  for (int y = rect.y() + 1; y < rect.bottom() - 1; ++y) {
    dot(rect.x(), y);
    dot(rect.right() - 1, y);
  }
}

gfx::ImageSkia CreateClassicCheckImage(float scale,
                                       bool is_radio,
                                       bool is_checked,
                                       Button::ButtonState button_state) {
  // Both kinds count their states the same way: four without the mark, then
  // four with it.
  static_assert(int{CBS_CHECKEDNORMAL} == int{RBS_CHECKEDNORMAL} &&
                int{CBS_UNCHECKEDDISABLED} == int{RBS_UNCHECKEDDISABLED});
  int state = is_checked ? CBS_CHECKEDNORMAL : CBS_UNCHECKEDNORMAL;
  switch (button_state) {
    case Button::STATE_HOVERED:
      state += 1;
      break;
    case Button::STATE_PRESSED:
      state += 2;
      break;
    case Button::STATE_DISABLED:
      state += 3;
      break;
    default:
      break;
  }
  return CreateClassicThemePartImage(gfx::Size(13, 13), scale, L"Button",
                                     is_radio ? BP_RADIOBUTTON : BP_CHECKBOX,
                                     state);
}

std::unique_ptr<Border> CreateClassicTextfieldBorder(
    const gfx::Insets& extra_insets,
    bool is_invalid) {
  return std::make_unique<ClassicTextfieldBorder>(extra_insets, is_invalid);
}

void PaintClassicCombobox(gfx::Canvas* canvas, const View& view, bool is_open) {
  const int state = !view.GetEnabled()      ? CBRO_DISABLED
                    : is_open               ? CBRO_PRESSED
                    : view.IsMouseHovered() ? CBRO_HOT
                                            : CBRO_NORMAL;
  PaintClassicThemePart(canvas, view.GetLocalBounds(), L"Combobox", CP_READONLY,
                        state);
  gfx::Rect arrow = view.GetLocalBounds();
  arrow.set_x(arrow.right() - kClassicComboboxArrowWidth);
  arrow.set_width(kClassicComboboxArrowWidth);
  PaintClassicThemePart(canvas, view.GetMirroredRect(arrow), L"Combobox",
                        CP_DROPDOWNBUTTONRIGHT,
                        view.GetEnabled() ? CBXSR_NORMAL : CBXSR_DISABLED);
}

}  // namespace views
