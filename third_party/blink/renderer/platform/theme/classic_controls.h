// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef THIRD_PARTY_BLINK_RENDERER_PLATFORM_THEME_CLASSIC_CONTROLS_H_
#define THIRD_PARTY_BLINK_RENDERER_PLATFORM_THEME_CLASSIC_CONTROLS_H_

#include <string>

#include "third_party/blink/public/mojom/frame/color_scheme.mojom-blink-forward.h"
#include "third_party/blink/public/platform/web_theme_engine.h"
#include "third_party/blink/renderer/platform/platform_export.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"

class SkBitmap;

namespace cc {
class PaintCanvas;
}

namespace blink {

class FontPlatformData;

// Controls drawn like Windows does it, from pictures: see
// public/web/web_classic_controls.h. Without pictures, everything here says no
// and Chromium's own code does it.

PLATFORM_EXPORT void ClearClassicControls();
PLATFORM_EXPORT void AddClassicControl(const std::string& name,
                                       const SkBitmap& picture,
                                       const gfx::Insets& edges);
PLATFORM_EXPORT void SetClassicScrollbarSize(int size);
PLATFORM_EXPORT void SetClassicTextFieldWholePixels(bool whole_pixels);

PLATFORM_EXPORT bool HasClassicControls();

// How wide a letter of this font is on average, like Windows counts it. 0: the
// font doesn't say.
PLATFORM_EXPORT float ClassicAverageCharacterWidth(
    const FontPlatformData& font);

// The width of a text field for this many characters. `average` is the width of
// one.
PLATFORM_EXPORT float ClassicTextFieldWidth(int characters,
                                            float average,
                                            const FontPlatformData& font);

// Empty if there's nothing special about it.
gfx::Size ClassicControlSize(WebThemeEngine::Part part);

// False if it has to be drawn the normal way.
bool PaintClassicControl(cc::PaintCanvas* canvas,
                         WebThemeEngine::Part part,
                         WebThemeEngine::State state,
                         const gfx::Rect& rect,
                         const WebThemeEngine::ExtraParams* extra_params,
                         bool forced_colors,
                         mojom::blink::ColorScheme color_scheme);

}  // namespace blink

#endif  // THIRD_PARTY_BLINK_RENDERER_PLATFORM_THEME_CLASSIC_CONTROLS_H_
