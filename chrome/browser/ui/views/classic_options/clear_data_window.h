// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_CLEAR_DATA_WINDOW_H_
#define CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_CLEAR_DATA_WINDOW_H_

#include "ui/gfx/native_ui_types.h"

class BrowserWindowInterface;

namespace classic_options {

// Chrome 5's "Clear Browsing Data". Returns false if this era has its settings
// in a tab.
bool ShowClearDataWindow(BrowserWindowInterface* browser);
// The same, over the options window.
void ShowClearDataWindowOver(BrowserWindowInterface* browser,
                             gfx::NativeWindow parent);

}  // namespace classic_options

#endif  // CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_CLEAR_DATA_WINDOW_H_
