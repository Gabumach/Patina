// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef THIRD_PARTY_BLINK_RENDERER_PLATFORM_THEME_OLD_CHROME_CONTROLS_H_
#define THIRD_PARTY_BLINK_RENDERER_PLATFORM_THEME_OLD_CHROME_CONTROLS_H_

#include "third_party/blink/public/mojom/frame/color_scheme.mojom-blink-forward.h"
#include "third_party/blink/public/platform/web_theme_engine.h"
#include "third_party/blink/renderer/platform/platform_export.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"

namespace cc {
class PaintCanvas;
}

namespace blink {

// The gray buttons, checkboxes and so on that Chrome drew itself until 2020,
// like in Chrome 66. While they're off, everything here says no and Chromium's
// own code does it. See public/web/web_classic_controls.h.

PLATFORM_EXPORT void SetOldChromeControls(bool on);
PLATFORM_EXPORT bool HasOldChromeControls();

// Empty if there's nothing special about it.
gfx::Size OldChromeControlSize(WebThemeEngine::Part part);

// False if it has to be drawn the normal way.
bool PaintOldChromeControl(cc::PaintCanvas* canvas,
                           WebThemeEngine::Part part,
                           WebThemeEngine::State state,
                           const gfx::Rect& rect,
                           const WebThemeEngine::ExtraParams* extra_params,
                           bool forced_colors,
                           mojom::blink::ColorScheme color_scheme);

}  // namespace blink

#endif  // THIRD_PARTY_BLINK_RENDERER_PLATFORM_THEME_OLD_CHROME_CONTROLS_H_
