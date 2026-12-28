// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef THIRD_PARTY_BLINK_PUBLIC_WEB_WEB_CLASSIC_CONTROLS_H_
#define THIRD_PARTY_BLINK_PUBLIC_WEB_WEB_CLASSIC_CONTROLS_H_

#include <string>
#include <vector>

#include "third_party/blink/public/platform/web_common.h"
#include "third_party/blink/public/platform/web_string.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "ui/gfx/geometry/insets.h"

namespace blink {

// One picture of a button, checkbox and so on. All names are in
// chrome/browser/ui/classic_era/windows_controls.cc.
struct WebClassicControl {
  std::string name;
  SkBitmap picture;
  // The parts at the edges that aren't stretched.
  gfx::Insets edges;
};

struct WebClassicControls {
  // Added to html.css, what the browser itself says about every page's look.
  WebString css;
  // Empty: Chromium's own controls.
  std::vector<WebClassicControl> pictures;
  int scrollbar_size = 0;
  // Text fields: count with characters of whole pixels.
  bool text_field_whole_pixels = false;
  // Instead of pictures: gray ones like in Chrome 66.
  bool old_chrome = false;
};

// How the controls in pages look. For all pages in this process.
BLINK_EXPORT void SetClassicControls(const WebClassicControls& controls);

}  // namespace blink

#endif  // THIRD_PARTY_BLINK_PUBLIC_WEB_WEB_CLASSIC_CONTROLS_H_
