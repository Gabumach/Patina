// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_CLASSIC_ABOUT_BOX_H_
#define CHROME_BROWSER_UI_VIEWS_CLASSIC_ABOUT_BOX_H_

class BrowserWindowInterface;

namespace chrome {

// Chrome 5's "About Chromium" window. Later versions have a page for that,
// chrome://help.
void ShowClassicAboutBox(BrowserWindowInterface* browser);

}  // namespace chrome

#endif  // CHROME_BROWSER_UI_VIEWS_CLASSIC_ABOUT_BOX_H_
