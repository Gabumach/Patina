// Copyright 2019 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_GFX_FONT_UTIL_H_
#define UI_GFX_FONT_UTIL_H_

#include "base/component_export.h"
#include "third_party/skia/include/core/SkRefCnt.h"

class SkFontMgr;

namespace gfx {

// Initialize the library fonts.
COMPONENT_EXPORT(GFX) void InitializeFonts();

// Returns the font manager for UI text. This is the default Skia font manager,
// except on Windows with --disable-direct-write, where UI text uses GDI.
COMPONENT_EXPORT(GFX) sk_sp<SkFontMgr> GetUIFontMgr();

}  // namespace gfx

#endif  // UI_GFX_FONT_UTIL_H_
