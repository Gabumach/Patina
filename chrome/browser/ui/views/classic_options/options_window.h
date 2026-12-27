// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_WINDOW_H_
#define CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_WINDOW_H_

class BrowserWindowInterface;

namespace classic_options {

// Chrome 5's options window. Returns false if this era has its settings in a
// tab.
bool ShowWindow(BrowserWindowInterface* browser);
void CloseWindow();

}  // namespace classic_options

#endif  // CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_WINDOW_H_
