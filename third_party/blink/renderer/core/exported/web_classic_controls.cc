// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "third_party/blink/public/web/web_classic_controls.h"

#include "third_party/blink/renderer/core/css/css_default_style_sheets.h"
#include "third_party/blink/renderer/core/page/page.h"
#include "third_party/blink/renderer/platform/theme/classic_controls.h"
#include "third_party/blink/renderer/platform/theme/old_chrome_controls.h"

namespace blink {

void SetClassicControls(const WebClassicControls& controls) {
  ClearClassicControls();
  for (const WebClassicControl& control : controls.pictures) {
    AddClassicControl(control.name, control.picture, control.edges);
  }
  SetClassicScrollbarSize(controls.scrollbar_size);
  SetClassicTextFieldWholePixels(controls.text_field_whole_pixels);
  SetOldChromeControls(controls.old_chrome);
  CSSDefaultStyleSheets::SetClassicStyle(controls.css);
  Page::PlatformColorsChanged();
}

}  // namespace blink
