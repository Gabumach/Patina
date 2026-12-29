// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/classic_era/windows_controls.h"

#include "build/build_config.h"

#if BUILDFLAG(IS_WIN)

#include <windows.h>

#include <uxtheme.h>
#include <vssym32.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/containers/span.h"
#include "base/strings/strcat.h"
#include "base/win/scoped_gdi_object.h"
#include "base/win/scoped_hdc.h"
#include "base/win/scoped_select_object.h"

namespace classic {

namespace {

// How wide a scrollbar is at 100%.
int ScrollbarSize() {
  static const auto for_dpi =
      reinterpret_cast<decltype(&::GetSystemMetricsForDpi)>(::GetProcAddress(
          ::GetModuleHandleW(L"user32.dll"), "GetSystemMetricsForDpi"));
  if (for_dpi) {
    return for_dpi(SM_CXVSCROLL, 96);
  }
  // Before Windows 10 there's one scale for all screens.
  base::win::ScopedGetDC screen(nullptr);
  return ::MulDiv(::GetSystemMetrics(SM_CXVSCROLL), 96,
                  ::GetDeviceCaps(screen, LOGPIXELSX));
}

// Where in Windows' theme a control is.
struct Control {
  const char* name;
  const wchar_t* theme;
  int part;
  // Windows' numbers for normal, hot (mouse over it), pressed, disabled and
  // focused. 0: it has no such state.
  std::array<int, 5> states;
};

constexpr std::array<const char*, 5> kStateNames = {
    "_normal", "_hot", "_pressed", "_disabled", "_focused"};

constexpr Control kControls[] = {
    {"button", L"BUTTON", BP_PUSHBUTTON, {1, 2, 3, 4, 5}},
    {"checkbox", L"BUTTON", BP_CHECKBOX, {1, 2, 3, 4}},
    {"checkbox_checked", L"BUTTON", BP_CHECKBOX, {5, 6, 7, 8}},
    {"checkbox_mixed", L"BUTTON", BP_CHECKBOX, {9, 10, 11, 12}},
    {"radio", L"BUTTON", BP_RADIOBUTTON, {1, 2, 3, 4}},
    {"radio_checked", L"BUTTON", BP_RADIOBUTTON, {5, 6, 7, 8}},
    {"field", L"EDIT", EP_EDITTEXT, {1, 2, 0, 4, 5}},
    {"list_button", L"COMBOBOX", CP_DROPDOWNBUTTON, {1, 2, 3, 4}},
    {"slider_track", L"TRACKBAR", TKP_TRACK, {1}},
    {"slider_track_vertical", L"TRACKBAR", TKP_TRACKVERT, {1}},
    {"slider_thumb", L"TRACKBAR", TKP_THUMBBOTTOM, {1, 2, 3, 5, 4}},
    {"slider_thumb_vertical", L"TRACKBAR", TKP_THUMBVERT, {1, 2, 3, 5, 4}},
    {"spin_up", L"SPIN", SPNP_UP, {1, 2, 3, 4}},
    {"spin_down", L"SPIN", SPNP_DOWN, {1, 2, 3, 4}},
    {"progress_bar", L"PROGRESS", PP_BAR, {1}},
    {"progress_bar_vertical", L"PROGRESS", PP_BARVERT, {1}},
    {"progress_fill", L"PROGRESS", PP_FILL, {1}},
    {"progress_fill_vertical", L"PROGRESS", PP_FILLVERT, {1}},
    {"progress_shine", L"PROGRESS", PP_MOVEOVERLAY, {1}},
    {"progress_shine_vertical", L"PROGRESS", PP_MOVEOVERLAYVERT, {1}},
    {"scroll_up", L"SCROLLBAR", SBP_ARROWBTN, {1, 2, 3, 4}},
    {"scroll_down", L"SCROLLBAR", SBP_ARROWBTN, {5, 6, 7, 8}},
    {"scroll_left", L"SCROLLBAR", SBP_ARROWBTN, {9, 10, 11, 12}},
    {"scroll_right", L"SCROLLBAR", SBP_ARROWBTN, {13, 14, 15, 16}},
    {"scroll_thumb", L"SCROLLBAR", SBP_THUMBBTNHORZ, {1, 2, 3, 4}},
    {"scroll_thumb_vertical", L"SCROLLBAR", SBP_THUMBBTNVERT, {1, 2, 3, 4}},
    {"scroll_grip", L"SCROLLBAR", SBP_GRIPPERHORZ, {1}},
    {"scroll_grip_vertical", L"SCROLLBAR", SBP_GRIPPERVERT, {1}},
    {"scroll_track", L"SCROLLBAR", SBP_LOWERTRACKHORZ, {1, 2, 3, 4}},
    {"scroll_track_vertical", L"SCROLLBAR", SBP_LOWERTRACKVERT, {1, 2, 3, 4}},
};

using Pixel = std::array<uint8_t, 4>;  // Blue, green, red, alpha.

struct Picture {
  Picture(int width, int height)
      : width(width), height(height), pixels(width * height) {}
  Pixel& at(int x, int y) { return pixels[y * width + x]; }
  const Pixel& at(int x, int y) const { return pixels[y * width + x]; }

  int width;
  int height;
  std::vector<Pixel> pixels;
};

bool Similar(const Pixel& a, const Pixel& b) {
  return std::ranges::equal(
      a, b, [](int one, int other) { return std::abs(one - other) <= 2; });
}

// How much of the sizes isn't stretched, on each side.
struct Edges {
  int left = 0;
  int top = 0;
  int right = 0;
  int bottom = 0;
};

Picture DrawOnColor(HTHEME theme,
                    int part,
                    int state,
                    int width,
                    int height,
                    uint8_t color) {
  Picture picture(width, height);
  BITMAPINFO info = {};
  info.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER),
                    .biWidth = width,
                    .biHeight = -height,  // The top line first.
                    .biPlanes = 1,
                    .biBitCount = 32,
                    .biCompression = BI_RGB};
  void* bits = nullptr;
  base::win::ScopedCreateDC dc(::CreateCompatibleDC(nullptr));
  base::win::ScopedGDIObject<HBITMAP> bitmap(
      ::CreateDIBSection(dc.Get(), &info, DIB_RGB_COLORS, &bits, nullptr, 0));
  if (!bits) {
    return picture;
  }
  // SAFETY: CreateDIBSection() made exactly this many 32 bit pixels.
  UNSAFE_BUFFERS(base::span<Pixel> pixels(static_cast<Pixel*>(bits),
                                          picture.pixels.size()));
  std::ranges::fill(pixels, Pixel{color, color, color, 0});
  {
    base::win::ScopedSelectObject selected(dc.Get(), bitmap.get());
    const RECT rect = {0, 0, width, height};
    ::DrawThemeBackground(theme, dc.Get(), part, state, &rect, nullptr);
    ::GdiFlush();
  }
  std::ranges::copy(pixels, picture.pixels.begin());
  return picture;
}

// GDI doesn't say how transparent something is. But drawn on black and on
// white, what's transparent looks different, and what isn't looks the same.
Picture Draw(HTHEME theme, int part, int state, int width, int height) {
  Picture picture = DrawOnColor(theme, part, state, width, height, 0);
  const Picture on_white = DrawOnColor(theme, part, state, width, height, 255);
  for (size_t i = 0; i < picture.pixels.size(); ++i) {
    Pixel& pixel = picture.pixels[i];
    int difference = 0;
    for (int c = 0; c < 3; ++c) {
      difference = std::max(difference, on_white.pixels[i][c] - pixel[c]);
    }
    pixel[3] = 255 - difference;
    for (int c = 0; c < 3; ++c) {
      pixel[c] = std::min(pixel[c], pixel[3]);
    }
  }
  return picture;
}

void Add(chrome::mojom::ClassicControls& controls,
         std::string name,
         const Picture& picture,
         const Edges& edges) {
  auto control = chrome::mojom::ClassicControl::New();
  control->name = std::move(name);
  control->width = picture.width;
  control->height = picture.height;
  control->left = edges.left;
  control->top = edges.top;
  control->right = edges.right;
  control->bottom = edges.bottom;
  for (const Pixel& pixel : picture.pixels) {
    control->pixels.insert(control->pixels.end(), pixel.begin(), pixel.end());
  }
  controls.pictures.push_back(std::move(control));
}

// A button with an arrow on it. The arrow isn't stretched when the button is,
// so they have to be two pictures. Windows only draws both at once: draw a big
// one, where there's a lot of empty button around the arrow. `big_size` is odd:
// there's one pixel in the middle.
void AddWithArrow(chrome::mojom::ClassicControls& controls,
                  const std::string& name,
                  const std::string& state_name,
                  HTHEME theme,
                  int part,
                  int state,
                  const SIZE& size,
                  const Edges& edges,
                  int big_size) {
  const int middle_pixel = big_size / 2;
  const Picture big = Draw(theme, part, state, big_size, big_size);

  // Where to find a pixel of the small picture in the big one.
  const auto position = [big_size](int i, int length, int start, int end) {
    if (i < start) {
      return i;
    }
    if (i >= length - end) {
      return big_size - (length - i);
    }
    const int middle = length - start - end;
    return start +
           (2 * (i - start) + 1) * (big_size - start - end) / (2 * middle);
  };
  Picture button(size.cx, size.cy);
  for (int y = 0; y < button.height; ++y) {
    for (int x = 0; x < button.width; ++x) {
      int big_x = position(x, size.cx, edges.left, edges.right);
      const int big_y = position(y, size.cy, edges.top, edges.bottom);
      if (x >= edges.left && x < size.cx - edges.right) {
        // Beside the arrow, not on it.
        big_x = edges.left;
      }
      button.at(x, y) = big.at(big_x, big_y);
    }
  }
  if (size.cy - edges.top - edges.bottom == 1) {
    for (int x = 0; x < button.width; ++x) {
      button.at(x, edges.top) =
          big.at(x < edges.left               ? x
                 : x >= size.cx - edges.right ? big_size - (int{size.cx} - x)
                                              : edges.left,
                 edges.top);
    }
  }
  Add(controls, base::StrCat({name, state_name}), button, edges);

  // The arrow: everything that isn't like the button beside it. With the button's
  // color in its soft edges, because it's always on this button.
  int reach_x = -1;
  int reach_y = -1;
  const auto is_arrow = [&](int x, int y) {
    return !Similar(big.at(x, y), big.at(edges.left, y));
  };
  for (int y = edges.top; y < big_size - edges.bottom; ++y) {
    for (int x = edges.left; x < big_size - edges.right; ++x) {
      if (is_arrow(x, y)) {
        reach_x = std::max(reach_x, std::abs(x - middle_pixel));
        reach_y = std::max(reach_y, std::abs(y - middle_pixel));
      }
    }
  }
  if (reach_x < 0) {
    return;
  }
  // Around the middle of the button, so it just has to be centered.
  Picture arrow(2 * reach_x + 1, 2 * reach_y + 1);
  for (int y = 0; y < arrow.height; ++y) {
    for (int x = 0; x < arrow.width; ++x) {
      const int big_x = middle_pixel - reach_x + x;
      const int big_y = middle_pixel - reach_y + y;
      if (is_arrow(big_x, big_y)) {
        arrow.at(x, y) = big.at(big_x, big_y);
      }
    }
  }
  Add(controls, base::StrCat({name, "_arrow", state_name}), arrow, Edges());
}

void AddControl(chrome::mojom::ClassicControls& controls,
                const Control& control) {
  const HTHEME theme = ::OpenThemeData(nullptr, control.theme);
  if (!theme) {
    return;
  }
  for (size_t i = 0; i < control.states.size(); ++i) {
    const int state = control.states[i];
    if (!state) {
      continue;
    }
    SIZE size = {};
    ::GetThemePartSize(theme, nullptr, control.part, state, nullptr, TS_TRUE,
                       &size);
    if (size.cx <= 0 || size.cy <= 0) {
      continue;
    }
    int background = BT_IMAGEFILE;
    ::GetThemeEnumValue(theme, control.part, state, TMT_BGTYPE, &background);
    int sizing = ST_STRETCH;
    ::GetThemeEnumValue(theme, control.part, state, TMT_SIZINGTYPE, &sizing);
    int glyph = GT_NONE;
    ::GetThemeEnumValue(theme, control.part, state, TMT_GLYPHTYPE, &glyph);

    MARGINS margins = {};
    if (background == BT_BORDERFILL) {
      // Just lines and a color.
      int line = 1;
      ::GetThemeInt(theme, control.part, state, TMT_BORDERSIZE, &line);
      margins = {line, line, line, line};
      size = {2 * line + 1, 2 * line + 1};
    } else if (sizing != ST_TRUESIZE) {
      ::GetThemeMargins(theme, nullptr, control.part, state, TMT_SIZINGMARGINS,
                        nullptr, &margins);
    }
    Edges edges = {margins.cxLeftWidth, margins.cyTopHeight,
                   margins.cxRightWidth, margins.cyBottomHeight};
    if (edges.left + edges.right >= size.cx ||
        edges.top + edges.bottom >= size.cy) {
      edges = Edges();
    }

    const std::string state_name = kStateNames[i];
    if (glyph == GT_IMAGEGLYPH || glyph == GT_FONTGLYPH) {
      // A scrollbar's arrow is bigger on a bigger button, so that one has to
      // have the real size.
      const int big_size = std::string_view(control.name).starts_with("scroll_")
                               ? ScrollbarSize() | 1
                               : 61;
      AddWithArrow(controls, control.name, state_name, theme, control.part,
                   state, size, edges, big_size);
    } else {
      Add(controls, base::StrCat({control.name, state_name}),
          Draw(theme, control.part, state, size.cx, size.cy), edges);
    }
  }
  ::CloseThemeData(theme);
}

}  // namespace

void AddWindowsControls(chrome::mojom::ClassicControls& controls) {
  if (!::IsThemeActive() || !::IsAppThemed()) {
    return;
  }
  for (const Control& control : kControls) {
    AddControl(controls, control);
  }
  controls.scrollbar_size = ScrollbarSize();
}

}  // namespace classic

#else

namespace classic {

void AddWindowsControls(chrome::mojom::ClassicControls& controls) {}

}  // namespace classic

#endif  // BUILDFLAG(IS_WIN)
