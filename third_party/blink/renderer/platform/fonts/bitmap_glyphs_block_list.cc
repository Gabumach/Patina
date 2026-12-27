// Copyright 2017 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "third_party/blink/renderer/platform/fonts/bitmap_glyphs_block_list.h"

#include <string_view>

#include "third_party/skia/include/core/SkTypeface.h"

namespace blink {

namespace {

// Calibri is the only font we encountered which has embeded bitmaps and
// vector outlines for Latin glyphs. We avoid using the bitmap glyphs
// because they cause issues with uneven spacing when combined with
// subpixel positioning, see
// https://bugs.chromium.org/p/chromium/issues/detail?id=707713#c5
constexpr const char* kBitmapGlyphsBlockList[] = {"Calibri", "Courier New"};

}  // namespace

bool BitmapGlyphsBlockList::ShouldAvoidEmbeddedBitmapsForTypeface(
    const SkTypeface& typeface) {
  SkString font_family_name;
  typeface.getFamilyName(&font_family_name);
  // Compare up to the first null: Skia's GDI port (--disable-direct-write)
  // includes the terminating null in family names.
  const std::string_view family(font_family_name.c_str());
  return family == kBitmapGlyphsBlockList[0] ||
         family == kBitmapGlyphsBlockList[1];
}

}  // namespace blink
