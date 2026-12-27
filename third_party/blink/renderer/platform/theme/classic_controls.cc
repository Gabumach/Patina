// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "third_party/blink/renderer/platform/theme/classic_controls.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <variant>

#include "base/no_destructor.h"
#include "cc/paint/paint_canvas.h"
#include "cc/paint/paint_flags.h"
#include "cc/paint/paint_image.h"
#include "cc/paint/paint_image_builder.h"
#include "third_party/blink/public/mojom/frame/color_scheme.mojom-blink.h"
#include "third_party/blink/renderer/platform/allow_discouraged_type.h"
#include "third_party/blink/renderer/platform/fonts/font_platform_data.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "third_party/skia/include/core/SkImage.h"
#include "third_party/skia/include/core/SkTypeface.h"
#include "ui/gfx/geometry/skia_conversions.h"

namespace blink {

namespace {

struct Picture {
  cc::PaintImage image;
  gfx::Insets edges;
};

struct Controls {
  std::map<std::string, Picture> pictures
      ALLOW_DISCOURAGED_TYPE("The names come from the browser as std::string");
  int scrollbar_size = 0;
  bool text_field_whole_pixels = false;
};

Controls& GetControls() {
  static base::NoDestructor<Controls> controls;
  return *controls;
}

const char* StateName(WebThemeEngine::State state) {
  switch (state) {
    case WebThemeEngine::kStateDisabled:
      return "_disabled";
    case WebThemeEngine::kStateHover:
      return "_hot";
    case WebThemeEngine::kStatePressed:
      return "_pressed";
    default:
      return "_normal";
  }
}

// "button" + "_hot". If that doesn't exist, it looks the same as always.
const Picture* Find(const std::string& name, const std::string& state) {
  const auto& pictures = GetControls().pictures;
  auto it = pictures.find(name + state);
  if (it == pictures.end()) {
    it = pictures.find(name + "_normal");
  }
  return it == pictures.end() ? nullptr : &it->second;
}

gfx::Size SizeOf(const std::string& name) {
  const Picture* const picture = Find(name, "_normal");
  return picture ? gfx::Size(picture->image.width(), picture->image.height())
                 : gfx::Size();
}

// Stretches the picture over `rect`, but not its edges.
void DrawStretched(cc::PaintCanvas* canvas,
                   const Picture* picture,
                   const gfx::Rect& rect,
                   bool only_edges = false) {
  if (!picture || rect.IsEmpty()) {
    return;
  }
  // Where one column (or line) of pieces ends and the next one starts, in the
  // picture and on the page.
  const auto stops = [](int length, int start, int end) {
    if (start + end > length) {
      // Too small for the edges.
      start = length * start / (start + end);
      end = length - start;
    }
    return std::array<int, 4>{0, start, length - end, length};
  };
  const cc::PaintImage& image = picture->image;
  const gfx::Insets& edges = picture->edges;
  const auto from_x = stops(image.width(), edges.left(), edges.right());
  const auto from_y = stops(image.height(), edges.top(), edges.bottom());
  const auto to_x = stops(rect.width(), edges.left(), edges.right());
  const auto to_y = stops(rect.height(), edges.top(), edges.bottom());
  for (size_t row = 0; row < 3; ++row) {
    for (size_t column = 0; column < 3; ++column) {
      const SkRect from = SkRect::MakeLTRB(from_x[column], from_y[row],
                                           from_x[column + 1], from_y[row + 1]);
      SkRect to = SkRect::MakeLTRB(to_x[column], to_y[row], to_x[column + 1],
                                   to_y[row + 1]);
      if (from.isEmpty() || to.isEmpty() ||
          (only_edges && row == 1 && column == 1)) {
        continue;
      }
      to.offset(rect.x(), rect.y());
      // No smoothing: it would mix in the pixels beside the piece.
      canvas->drawImageRect(image, from, to, SkSamplingOptions(),
                            /*flags=*/nullptr,
                            SkCanvas::kStrict_SrcRectConstraint);
    }
  }
}

// In its real size, in the middle of `rect`.
void DrawCentered(cc::PaintCanvas* canvas,
                  const Picture* picture,
                  const gfx::Rect& rect) {
  if (!picture || rect.IsEmpty()) {
    return;
  }
  const int width = picture->image.width();
  const int height = picture->image.height();
  DrawStretched(
      canvas, picture,
      gfx::Rect(rect.x() + (rect.width() - width) / 2,
                rect.y() + (rect.height() - height) / 2, width, height));
}

// A button with an arrow on it.
void DrawWithArrow(cc::PaintCanvas* canvas,
                   const std::string& name,
                   const char* state,
                   const gfx::Rect& rect) {
  DrawStretched(canvas, Find(name, state), rect);
  DrawCentered(canvas, Find(name + "_arrow", state), rect);
}

void Fill(cc::PaintCanvas* canvas, const gfx::Rect& rect, SkColor color) {
  if (SkColorGetA(color) == 0) {
    return;
  }
  cc::PaintFlags flags;
  flags.setColor(color);
  flags.setAntiAlias(false);
  canvas->drawRect(gfx::RectToSkRect(rect), flags);
}

// The frame around text fields and lists, with the page's own color in it.
void DrawField(cc::PaintCanvas* canvas,
               const char* state,
               const gfx::Rect& rect,
               SkColor color) {
  const Picture* const frame = Find("field", state);
  if (!frame) {
    return;
  }
  // Windows has its own color for the inside, but the page's always wins.
  DrawStretched(canvas, frame, rect, /*only_edges=*/true);
  gfx::Rect inside = rect;
  inside.Inset(frame->edges);
  Fill(canvas, inside, color);
}

void DrawMenuList(cc::PaintCanvas* canvas,
                  const char* state,
                  const gfx::Rect& rect,
                  const WebThemeEngine::MenuListExtraParams& list) {
  if (list.has_border) {
    DrawField(canvas, state, rect, list.background_color);
  }
  if (list.arrow_direction != WebThemeEngine::ArrowDirection::kDown) {
    // Vertical text: a button below or above it.
    const int size = GetControls().scrollbar_size;
    const int middle = list.arrow_y + list.arrow_size / 2;
    DrawWithArrow(
        canvas, "list_button", state,
        gfx::Rect(rect.x() + 1, middle - size / 2, rect.width() - 2, size));
    return;
  }
  // Blink says where its own arrow would be, in the middle of where our button
  // goes.
  const int width = std::min(GetControls().scrollbar_size, rect.width());
  const int middle = list.arrow_x + list.arrow_size / 2;
  DrawWithArrow(
      canvas, "list_button", state,
      gfx::Rect(std::clamp(middle - width / 2, rect.x(), rect.right() - width),
                rect.y() + 1, width, rect.height() - 2));
}

void DrawProgressBar(cc::PaintCanvas* canvas,
                     const gfx::Rect& rect,
                     const WebThemeEngine::ProgressBarExtraParams& bar) {
  const std::string kind = bar.is_horizontal ? "" : "_vertical";
  const gfx::Rect value(bar.value_rect_x, bar.value_rect_y,
                        bar.value_rect_width, bar.value_rect_height);
  DrawStretched(canvas, Find("progress_bar" + kind, ""), rect);
  // A light that moves over the bar if it doesn't know how far it is.
  DrawStretched(
      canvas,
      Find((bar.determinate ? "progress_fill" : "progress_shine") + kind, ""),
      value);
}

constexpr SkFontTableTag kHeadTable = SkSetFourByteTag('h', 'e', 'a', 'd');
constexpr SkFontTableTag kOs2Table = SkSetFourByteTag('O', 'S', '/', '2');

// A 16 bit number from one of the font's own tables. 0 if it isn't there.
int FontTableNumber(const FontPlatformData& font,
                    SkFontTableTag table,
                    size_t position) {
  std::array<uint8_t, 2> bytes;
  SkTypeface* const typeface = font.Typeface();
  if (!typeface ||
      typeface->getTableData(
          table, position,
          bytes.size(), bytes.data()) != bytes.size()) {
    return 0;
  }
  return static_cast<int16_t>(bytes[0] << 8 | bytes[1]);
}

int UnitsPerEm(const FontPlatformData& font) {
  const int units = FontTableNumber(font, kHeadTable, 18);
  return units > 0 ? units : 2048;
}

}  // namespace

void ClearClassicControls() {
  GetControls() = Controls();
}

void AddClassicControl(const std::string& name,
                       const SkBitmap& picture,
                       const gfx::Insets& edges) {
  GetControls().pictures[name] = {
      cc::PaintImageBuilder::WithDefault()
          .set_id(cc::PaintImage::GetNextId())
          .set_image(SkImages::RasterFromBitmap(picture),
                     cc::PaintImage::GetNextContentId())
          .TakePaintImage(),
      edges};
}

void SetClassicScrollbarSize(int size) {
  GetControls().scrollbar_size = size;
}

void SetClassicTextFieldWholePixels(bool whole_pixels) {
  GetControls().text_field_whole_pixels = whole_pixels;
}

float ClassicAverageCharacterWidth(const FontPlatformData& font) {
  // 156 originally: the width of "x", because Skia doesn't know this number.
  const float average =
      FontTableNumber(font, kOs2Table, 2) * font.size() / UnitsPerEm(font);
  return GetControls().text_field_whole_pixels ? std::round(average) : average;
}

float ClassicTextFieldWidth(int characters,
                            float average,
                            const FontPlatformData& font) {
  // Some extra room, as much as the widest character needs. Windows gets that
  // from the box around all characters. What Skia says (156 uses that) is a lot
  // more for Arial.
  const int box =
      FontTableNumber(font, kHeadTable, 40) - FontTableNumber(font, kHeadTable, 36);
  const float extra =
      std::max(box * font.size() / UnitsPerEm(font) - average, 0.f);
  return std::floor(characters * average + extra);
}

bool HasClassicControls() {
  return !GetControls().pictures.empty();
}

gfx::Size ClassicControlSize(WebThemeEngine::Part part) {
  if (!HasClassicControls()) {
    return gfx::Size();
  }
  const int scrollbar = GetControls().scrollbar_size;
  switch (part) {
    case WebThemeEngine::kPartCheckbox:
      return SizeOf("checkbox");
    case WebThemeEngine::kPartRadio:
      return SizeOf("radio");
    case WebThemeEngine::kPartSliderThumb:
      // Chrome 5: the same for every Windows theme.
      return gfx::Size(11, 21);
    case WebThemeEngine::kPartScrollbarDownArrow:
    case WebThemeEngine::kPartScrollbarLeftArrow:
    case WebThemeEngine::kPartScrollbarRightArrow:
    case WebThemeEngine::kPartScrollbarUpArrow:
    case WebThemeEngine::kPartScrollbarHorizontalThumb:
    case WebThemeEngine::kPartScrollbarVerticalThumb:
    case WebThemeEngine::kPartScrollbarHorizontalTrack:
    case WebThemeEngine::kPartScrollbarVerticalTrack:
      return gfx::Size(scrollbar, scrollbar);
    case WebThemeEngine::kPartInnerSpinButton:
      // Only the width counts.
      return gfx::Size(15, 15);
    default:
      return gfx::Size();
  }
}

bool PaintClassicControl(cc::PaintCanvas* canvas,
                         WebThemeEngine::Part part,
                         WebThemeEngine::State state,
                         const gfx::Rect& rect,
                         const WebThemeEngine::ExtraParams* extra_params,
                         bool forced_colors,
                         mojom::blink::ColorScheme color_scheme) {
  // Windows' controls are always light. The text of a dark page would be
  // unreadable on them.
  if (!HasClassicControls() || forced_colors ||
      color_scheme == mojom::blink::ColorScheme::kDark) {
    return false;
  }
  const char* const state_name = StateName(state);
  switch (part) {
    case WebThemeEngine::kPartCheckbox: {
      const auto& button =
          std::get<WebThemeEngine::ButtonExtraParams>(*extra_params);
      DrawCentered(canvas,
                   Find(button.indeterminate ? "checkbox_mixed"
                        : button.checked     ? "checkbox_checked"
                                             : "checkbox",
                        state_name),
                   rect);
      return true;
    }
    case WebThemeEngine::kPartRadio: {
      const auto& button =
          std::get<WebThemeEngine::ButtonExtraParams>(*extra_params);
      DrawCentered(canvas,
                   Find(button.checked ? "radio_checked" : "radio", state_name),
                   rect);
      return true;
    }
    case WebThemeEngine::kPartButton: {
      const auto& button =
          std::get<WebThemeEngine::ButtonExtraParams>(*extra_params);
      const bool shows_focus = button.is_focused &&
                               state != WebThemeEngine::kStateDisabled &&
                               state != WebThemeEngine::kStatePressed;
      DrawStretched(
          canvas, Find("button", shows_focus ? "_focused" : state_name), rect);
      return true;
    }
    case WebThemeEngine::kPartTextField: {
      const auto& field =
          std::get<WebThemeEngine::TextFieldExtraParams>(*extra_params);
      const bool shows_focus =
          field.is_focused && state != WebThemeEngine::kStateDisabled;
      DrawField(canvas, shows_focus ? "_focused" : state_name, rect,
                field.background_color);
      return true;
    }
    case WebThemeEngine::kPartMenuList:
      DrawMenuList(
          canvas, state_name, rect,
          std::get<WebThemeEngine::MenuListExtraParams>(*extra_params));
      return true;
    case WebThemeEngine::kPartSliderTrack: {
      // Chrome 5: always 4 pixels thick, in the middle.
      constexpr int kThickness = 4;
      gfx::Rect track = rect;
      if (std::get<WebThemeEngine::SliderExtraParams>(*extra_params).vertical) {
        track.set_x(rect.x() + (rect.width() - kThickness) / 2);
        track.set_width(kThickness);
        DrawStretched(canvas, Find("slider_track_vertical", ""), track);
      } else {
        track.set_y(rect.y() + (rect.height() - kThickness) / 2);
        track.set_height(kThickness);
        DrawStretched(canvas, Find("slider_track", ""), track);
      }
      return true;
    }
    case WebThemeEngine::kPartSliderThumb: {
      const auto& slider =
          std::get<WebThemeEngine::SliderExtraParams>(*extra_params);
      if (slider.vertical) {
        DrawStretched(canvas, Find("slider_thumb_vertical", state_name), rect);
      } else {
        DrawCentered(canvas, Find("slider_thumb", state_name), rect);
      }
      return true;
    }
    case WebThemeEngine::kPartInnerSpinButton: {
      const auto& spin =
          std::get<WebThemeEngine::InnerSpinButtonExtraParams>(*extra_params);
      if (spin.spin_arrows_direction !=
          WebThemeEngine::SpinArrowsDirection::kUpDown) {
        return false;
      }
      // Two buttons. `state` is about the one with the mouse on it.
      const bool one_is_normal = state == WebThemeEngine::kStateHover ||
                                 state == WebThemeEngine::kStatePressed;
      gfx::Rect up = rect;
      up.set_height(rect.height() / 2);
      gfx::Rect down = rect;
      down.set_y(up.bottom());
      down.set_height(rect.height() - up.height());
      DrawWithArrow(canvas, "spin_up",
                    one_is_normal && !spin.spin_up ? "_normal" : state_name,
                    up);
      DrawWithArrow(canvas, "spin_down",
                    one_is_normal && spin.spin_up ? "_normal" : state_name,
                    down);
      return true;
    }
    case WebThemeEngine::kPartProgressBar:
      DrawProgressBar(
          canvas, rect,
          std::get<WebThemeEngine::ProgressBarExtraParams>(*extra_params));
      return true;

    // Scrollbars. If the page has its own colors for them, it gets those.
    case WebThemeEngine::kPartScrollbarDownArrow:
    case WebThemeEngine::kPartScrollbarLeftArrow:
    case WebThemeEngine::kPartScrollbarRightArrow:
    case WebThemeEngine::kPartScrollbarUpArrow:
      if (std::get<WebThemeEngine::ScrollbarButtonExtraParams>(*extra_params)
              .thumb_color) {
        return false;
      }
      DrawWithArrow(
          canvas,
          part == WebThemeEngine::kPartScrollbarDownArrow    ? "scroll_down"
          : part == WebThemeEngine::kPartScrollbarLeftArrow  ? "scroll_left"
          : part == WebThemeEngine::kPartScrollbarRightArrow ? "scroll_right"
                                                             : "scroll_up",
          state_name, rect);
      return true;
    case WebThemeEngine::kPartScrollbarHorizontalThumb:
    case WebThemeEngine::kPartScrollbarVerticalThumb: {
      if (std::get<WebThemeEngine::ScrollbarThumbExtraParams>(*extra_params)
              .thumb_color) {
        return false;
      }
      const std::string kind =
          part == WebThemeEngine::kPartScrollbarVerticalThumb ? "_vertical"
                                                              : "";
      const Picture* const thumb = Find("scroll_thumb" + kind, state_name);
      if (thumb && (rect.width() < thumb->edges.width() ||
                    rect.height() < thumb->edges.height())) {
        return true;  // Chrome 5: no room, no thumb.
      }
      DrawStretched(canvas, thumb, rect);
      DrawCentered(canvas, Find("scroll_grip" + kind, ""), rect);
      return true;
    }
    case WebThemeEngine::kPartScrollbarHorizontalTrack:
    case WebThemeEngine::kPartScrollbarVerticalTrack:
      if (std::get<WebThemeEngine::ScrollbarTrackExtraParams>(*extra_params)
              .track_color) {
        return false;
      }
      DrawStretched(canvas,
                    Find(part == WebThemeEngine::kPartScrollbarVerticalTrack
                             ? "scroll_track_vertical"
                             : "scroll_track",
                         state_name),
                    rect);
      return true;
    case WebThemeEngine::kPartScrollbarCorner:
      // Chrome 5: just white.
      Fill(canvas, rect, SK_ColorWHITE);
      return true;
    default:
      return false;
  }
}

}  // namespace blink
