// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "third_party/blink/renderer/platform/theme/old_chrome_controls.h"

#include <algorithm>
#include <array>
#include <optional>
#include <variant>

#include "cc/paint/paint_canvas.h"
#include "cc/paint/paint_flags.h"
#include "cc/paint/paint_shader.h"
#include "third_party/blink/public/mojom/frame/color_scheme.mojom-blink.h"
#include "third_party/skia/include/core/SkColor.h"
#include "third_party/skia/include/core/SkPathBuilder.h"
#include "third_party/skia/include/core/SkRRect.h"
#include "ui/gfx/geometry/skia_conversions.h"

namespace blink {

namespace {

// All numbers here are from Chrome 47's native_theme_base.cc. Chrome 66 still
// had the same.

bool g_on = false;

constexpr SkColor kFocusRing = SkColorSetRGB(0x4D, 0x90, 0xFE);
constexpr SkColor kFieldBorder = SkColorSetRGB(0xA9, 0xA9, 0xA9);

void Fill(cc::PaintCanvas* canvas, const SkRect& rect, SkColor color) {
  if (rect.isEmpty() || SkColorGetA(color) == 0) {
    return;
  }
  cc::PaintFlags flags;
  flags.setColor(color);
  canvas->drawRect(rect, flags);
}

// From the color at the top to the one at the bottom.
void FillWithGradient(cc::PaintCanvas* canvas,
                      const SkRRect& shape,
                      float top,
                      float bottom,
                      SkColor from,
                      SkColor to) {
  const std::array<SkPoint, 2> points = {SkPoint::Make(0, top),
                                         SkPoint::Make(0, bottom)};
  const std::array<SkColor4f, 2> colors = {SkColor4f::FromColor(from),
                                           SkColor4f::FromColor(to)};
  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  flags.setShader(cc::PaintShader::MakeLinearGradient(
      points.data(), colors.data(), /*pos=*/nullptr, colors.size(),
      SkTileMode::kClamp));
  canvas->drawRRect(shape, flags);
}

void Outline(cc::PaintCanvas* canvas, const SkRRect& shape, SkColor color) {
  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  flags.setStyle(cc::PaintFlags::kStroke_Style);
  flags.setStrokeWidth(1);
  flags.setColor(color);
  canvas->drawRRect(shape, flags);
}

// The gray square or circle. Returns where the mark goes, if there's room.
std::optional<SkRect> PaintBox(cc::PaintCanvas* canvas,
                               WebThemeEngine::State state,
                               const gfx::Rect& rect,
                               std::optional<float> corner) {
  const int size = std::min(rect.width(), rect.height());
  SkRect box =
      SkRect::MakeXYWH(rect.x() + (rect.width() - size) / 2,
                       rect.y() + (rect.height() - size) / 2, size, size);
  if (size <= 2) {
    Fill(canvas, box, SkColorSetRGB(0x88, 0x88, 0x88));
    return std::nullopt;
  }
  // One pixel less for the shadow.
  box.fRight -= 1;
  box.fBottom -= 1;
  const float radius = corner.value_or(size / 2.f);

  if (state != WebThemeEngine::kStatePressed &&
      state != WebThemeEngine::kStateDisabled) {
    cc::PaintFlags shadow;
    shadow.setAntiAlias(true);
    shadow.setColor(SkColorSetA(
        SK_ColorBLACK, state == WebThemeEngine::kStateHover ? 0x1F : 0x15));
    canvas->drawRRect(SkRRect::MakeRectXY(box.makeOffset(0, 1), radius, radius),
                      shadow);
  }

  SkColor from = SkColorSetRGB(0xED, 0xED, 0xED);
  SkColor to = SkColorSetRGB(0xDE, 0xDE, 0xDE);
  SkColor edge = SkColorSetA(SK_ColorBLACK, 0x40);
  if (state == WebThemeEngine::kStatePressed) {
    from = SkColorSetRGB(0xE7, 0xE7, 0xE7);
    to = SkColorSetRGB(0xD7, 0xD7, 0xD7);
  } else if (state == WebThemeEngine::kStateHover) {
    from = SkColorSetRGB(0xF0, 0xF0, 0xF0);
    to = SkColorSetRGB(0xE0, 0xE0, 0xE0);
    edge = SkColorSetA(SK_ColorBLACK, 0x4D);
  } else if (state == WebThemeEngine::kStateDisabled) {
    from = SkColorSetA(from, 0x80);
    to = SkColorSetA(to, 0x80);
    edge = SkColorSetA(SK_ColorBLACK, 0x20);
  }
  FillWithGradient(canvas, SkRRect::MakeRectXY(box, radius, radius),
                   box.y() + box.height() * 0.19f,
                   box.y() + box.height() * 0.38f, from, to);
  box.inset(0.5f, 0.5f);
  Outline(canvas, SkRRect::MakeRectXY(box, radius, radius), edge);
  return box;
}

void PaintCheckbox(cc::PaintCanvas* canvas,
                   WebThemeEngine::State state,
                   const gfx::Rect& rect,
                   const WebThemeEngine::ButtonExtraParams& button) {
  const std::optional<SkRect> box = PaintBox(canvas, state, rect, 2.f);
  if (!box || (!button.checked && !button.indeterminate)) {
    return;
  }
  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  flags.setStyle(cc::PaintFlags::kStroke_Style);
  flags.setColor(SkColorSetA(
      SK_ColorBLACK, state == WebThemeEngine::kStateDisabled ? 0x59 : 0xB3));
  if (button.indeterminate) {
    flags.setStrokeWidth(box->height() * 0.2f);
    canvas->drawLine(box->x() + box->width() * 0.16f, box->centerY(),
                     box->right() - box->width() * 0.16f, box->centerY(),
                     flags);
    return;
  }
  SkPathBuilder mark;
  mark.moveTo(box->x() + box->width() * 0.2f, box->centerY());
  mark.rLineTo(box->width() * 0.2f, box->height() * 0.2f);
  mark.lineTo(box->right() - box->width() * 0.2f,
              box->y() + box->height() * 0.2f);
  flags.setStrokeWidth(box->height() * 0.23f);
  canvas->drawPath(mark.detach(), flags);
}

void PaintRadio(cc::PaintCanvas* canvas,
                WebThemeEngine::State state,
                const gfx::Rect& rect,
                const WebThemeEngine::ButtonExtraParams& button) {
  const std::optional<SkRect> box =
      PaintBox(canvas, state, rect, /*corner=*/std::nullopt);
  if (!box || !button.checked) {
    return;
  }
  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  flags.setColor(SkColorSetARGB(
      state == WebThemeEngine::kStateDisabled ? 0x80 : 0xFF, 0x66, 0x66, 0x66));
  canvas->drawRRect(SkRRect::MakeOval(box->makeInset(box->width() * 0.25f,
                                                     box->height() * 0.25f)),
                    flags);
}

void PaintButton(cc::PaintCanvas* canvas,
                 WebThemeEngine::State state,
                 const gfx::Rect& rect,
                 const WebThemeEngine::ButtonExtraParams& button) {
  constexpr SkColor kBase = SkColorSetRGB(0xDD, 0xDD, 0xDD);
  constexpr SkColor kLight = SkColorSetRGB(0xF8, 0xF8, 0xF8);
  SkRect shape = gfx::RectToSkRect(rect);
  if (rect.width() < 5 || rect.height() < 5) {
    Fill(canvas, shape, kBase);
    return;
  }
  const bool pressed = state == WebThemeEngine::kStatePressed;
  FillWithGradient(canvas, SkRRect::MakeRectXY(shape, 1, 1), shape.y(),
                   shape.bottom() - 1, pressed ? kBase : kLight,
                   pressed ? kLight : kBase);
  shape.inset(0.5f, 0.5f);
  Outline(
      canvas, SkRRect::MakeRectXY(shape, 1, 1),
      button.is_focused
          ? kFocusRing
          : SkColorSetA(SK_ColorBLACK,
                        state == WebThemeEngine::kStateHover ? 0x80 : 0x55));
}

void PaintField(cc::PaintCanvas* canvas,
                const gfx::Rect& rect,
                SkColor color,
                bool has_border) {
  const SkRect all = gfx::RectToSkRect(rect);
  Fill(canvas, all, color);
  if (!has_border) {
    return;
  }
  // The corners stay the page's color, which makes them look round.
  Fill(canvas, SkRect::MakeXYWH(all.x(), all.y(), 1, all.height()),
       kFieldBorder);
  Fill(canvas, SkRect::MakeXYWH(all.right() - 1, all.y(), 1, all.height()),
       kFieldBorder);
  Fill(canvas, SkRect::MakeXYWH(all.x() + 1, all.y(), all.width() - 2, 1),
       kFieldBorder);
  Fill(canvas,
       SkRect::MakeXYWH(all.x() + 1, all.bottom() - 1, all.width() - 2, 1),
       kFieldBorder);
}

void PaintMenuList(cc::PaintCanvas* canvas,
                   const gfx::Rect& rect,
                   const WebThemeEngine::MenuListExtraParams& list) {
  // With round corners, the page has painted the rest already.
  if (!list.has_border_radius) {
    PaintField(canvas, rect, list.background_color, list.has_border);
  }
  const float zoom = std::max(list.zoom, 1.f);
  const float size = 6 * zoom;
  float x;
  float y;
  if (list.arrow_direction == WebThemeEngine::ArrowDirection::kDown) {
    x = list.arrow_x < rect.CenterPoint().x() ? rect.x() + 7 * zoom
                                              : rect.right() - 13 * zoom;
    y = rect.y() + rect.height() / 2 - size / 2;
  } else {
    // Vertical text: at the end of it.
    x = rect.x() + rect.width() / 2 - size / 2;
    y = list.arrow_y + (list.arrow_size - size) / 2;
  }
  SkPathBuilder arrow;
  arrow.moveTo(x, y);
  arrow.rLineTo(size, 0);
  arrow.rLineTo(-size / 2, size);
  arrow.close();
  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  flags.setColor(list.arrow_color);
  canvas->drawPath(arrow.detach(), flags);
}

void PaintSliderTrack(cc::PaintCanvas* canvas,
                      const gfx::Rect& rect,
                      const WebThemeEngine::SliderExtraParams& slider) {
  const int half = std::max(1, static_cast<int>(2 * slider.zoom));
  gfx::Rect track = rect;
  if (slider.vertical) {
    track.set_x(rect.x() + rect.width() / 2 - half);
    track.set_width(2 * half);
  } else {
    track.set_y(rect.y() + rect.height() / 2 - half);
    track.set_height(2 * half);
  }
  track.Intersect(rect);
  Fill(canvas, gfx::RectToSkRect(track), SkColorSetRGB(0xE3, 0xDD, 0xD8));
}

void PaintSliderThumb(cc::PaintCanvas* canvas,
                      WebThemeEngine::State state,
                      const gfx::Rect& rect,
                      const WebThemeEngine::SliderExtraParams& slider) {
  constexpr SkColor kLine = SkColorSetRGB(0x9D, 0x96, 0x8E);
  const bool hot = state == WebThemeEngine::kStateHover || slider.in_drag;
  const SkColor light = hot ? SK_ColorWHITE : SkColorSetRGB(0xF4, 0xF2, 0xEF);
  const SkColor dark =
      hot ? SkColorSetRGB(0xF4, 0xF2, 0xEF) : SkColorSetRGB(0xEA, 0xE5, 0xE0);
  const gfx::Point middle(rect.x() + rect.width() / 2,
                          rect.y() + rect.height() / 2);
  SkRect first = gfx::RectToSkRect(rect);
  SkRect second = first;
  if (slider.vertical) {
    first.fRight = second.fLeft = middle.x() + 1;
  } else {
    first.fBottom = second.fTop = middle.y() + 1;
  }
  Fill(canvas, first, light);
  Fill(canvas, second, dark);

  cc::PaintFlags outline;
  outline.setStyle(cc::PaintFlags::kStroke_Style);
  outline.setStrokeWidth(1);
  outline.setColor(kLine);
  canvas->drawRect(gfx::RectToSkRect(rect).makeInset(0.5f, 0.5f), outline);

  if (rect.width() > 10 && rect.height() > 10) {
    for (const int offset : {-3, 0, 3}) {
      Fill(canvas, SkRect::MakeXYWH(middle.x() - 2, middle.y() + offset, 5, 1),
           kLine);
    }
  }
}

void PaintSpinArrow(cc::PaintCanvas* canvas,
                    const gfx::Rect& rect,
                    bool up,
                    WebThemeEngine::State state) {
  SkColor arrow = SkColorSetRGB(0x50, 0x50, 0x50);
  if (state == WebThemeEngine::kStateDisabled) {
    arrow = SkColorSetRGB(0xA3, 0xA3, 0xA3);
  } else {
    SkColor back = SkColorSetRGB(0xF1, 0xF1, 0xF1);
    if (state == WebThemeEngine::kStateHover) {
      back = SkColorSetRGB(0xD2, 0xD2, 0xD2);
    } else if (state == WebThemeEngine::kStatePressed) {
      back = SkColorSetRGB(0x78, 0x78, 0x78);
      arrow = SK_ColorWHITE;
    }
    Fill(canvas, gfx::RectToSkRect(rect), back);
  }
  // Lines of 7, 5, 3 and 1 pixels.
  const int x = rect.x() + rect.width() / 2 - 3;
  const int y = rect.y() + rect.height() / 2 + 1;
  for (int i = 0; i < 4; ++i) {
    Fill(canvas,
         SkRect::MakeXYWH(x + i, up ? y + 1 - i : y - 3 + i, 7 - 2 * i, 1),
         arrow);
  }
}

void PaintSpinButton(cc::PaintCanvas* canvas,
                     WebThemeEngine::State state,
                     const gfx::Rect& rect,
                     const WebThemeEngine::InnerSpinButtonExtraParams& spin) {
  if (spin.read_only) {
    state = WebThemeEngine::kStateDisabled;
  }
  // `state` is about the one with the mouse on it.
  const WebThemeEngine::State other = state == WebThemeEngine::kStateDisabled
                                          ? state
                                          : WebThemeEngine::kStateNormal;
  gfx::Rect half = rect;
  half.set_height(rect.height() / 2);
  PaintSpinArrow(canvas, half, /*up=*/true, spin.spin_up ? state : other);
  half.set_y(half.bottom());
  PaintSpinArrow(canvas, half, /*up=*/false, spin.spin_up ? other : state);
}

void PaintProgressBar(cc::PaintCanvas* canvas,
                      const gfx::Rect& rect,
                      const WebThemeEngine::ProgressBarExtraParams& bar) {
  constexpr SkColor kLine = SkColorSetRGB(0xA4, 0xA4, 0xA4);
  // Chrome 47's pictures were 19 pixels high, with an edge of one, and got
  // stretched.
  const float edge = std::max(1.f, rect.height() / 19.f);
  const SkRect all = gfx::RectToSkRect(rect);
  Fill(canvas, all, SK_ColorWHITE);
  Fill(canvas,
       SkRect::MakeXYWH(bar.value_rect_x, bar.value_rect_y,
                        bar.value_rect_width, bar.value_rect_height),
       SkColorSetRGB(0x7E, 0x97, 0xA9));
  cc::PaintFlags outline;
  outline.setAntiAlias(true);
  outline.setStyle(cc::PaintFlags::kStroke_Style);
  outline.setStrokeWidth(edge);
  outline.setColor(kLine);
  canvas->drawRect(all.makeInset(edge / 2, edge / 2), outline);
}

}  // namespace

void SetOldChromeControls(bool on) {
  g_on = on;
}

gfx::Size OldChromeControlSize(WebThemeEngine::Part part) {
  // Everything else is as big as today.
  return g_on && part == WebThemeEngine::kPartSliderThumb ? gfx::Size(11, 21)
                                                          : gfx::Size();
}

bool PaintOldChromeControl(cc::PaintCanvas* canvas,
                           WebThemeEngine::Part part,
                           WebThemeEngine::State state,
                           const gfx::Rect& rect,
                           const WebThemeEngine::ExtraParams* extra_params,
                           bool forced_colors,
                           mojom::blink::ColorScheme color_scheme) {
  // They only existed in light.
  if (!g_on || forced_colors ||
      color_scheme == mojom::blink::ColorScheme::kDark) {
    return false;
  }
  switch (part) {
    case WebThemeEngine::kPartCheckbox:
      PaintCheckbox(canvas, state, rect,
                    std::get<WebThemeEngine::ButtonExtraParams>(*extra_params));
      return true;
    case WebThemeEngine::kPartRadio:
      PaintRadio(canvas, state, rect,
                 std::get<WebThemeEngine::ButtonExtraParams>(*extra_params));
      return true;
    case WebThemeEngine::kPartButton:
      PaintButton(canvas, state, rect,
                  std::get<WebThemeEngine::ButtonExtraParams>(*extra_params));
      return true;
    case WebThemeEngine::kPartTextField: {
      const auto& field =
          std::get<WebThemeEngine::TextFieldExtraParams>(*extra_params);
      PaintField(canvas, rect, field.background_color, field.has_border);
      return true;
    }
    case WebThemeEngine::kPartMenuList:
      PaintMenuList(
          canvas, rect,
          std::get<WebThemeEngine::MenuListExtraParams>(*extra_params));
      return true;
    case WebThemeEngine::kPartSliderTrack:
      PaintSliderTrack(
          canvas, rect,
          std::get<WebThemeEngine::SliderExtraParams>(*extra_params));
      return true;
    case WebThemeEngine::kPartSliderThumb:
      PaintSliderThumb(
          canvas, state, rect,
          std::get<WebThemeEngine::SliderExtraParams>(*extra_params));
      return true;
    case WebThemeEngine::kPartInnerSpinButton: {
      const auto& spin =
          std::get<WebThemeEngine::InnerSpinButtonExtraParams>(*extra_params);
      if (spin.spin_arrows_direction !=
          WebThemeEngine::SpinArrowsDirection::kUpDown) {
        return false;
      }
      PaintSpinButton(canvas, state, rect, spin);
      return true;
    }
    case WebThemeEngine::kPartProgressBar:
      PaintProgressBar(
          canvas, rect,
          std::get<WebThemeEngine::ProgressBarExtraParams>(*extra_params));
      return true;
    default:
      return false;  // Scrollbars.
  }
}

}  // namespace blink
