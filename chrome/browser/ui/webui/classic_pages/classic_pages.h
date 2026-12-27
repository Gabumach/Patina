// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_PAGES_H_
#define CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_PAGES_H_

namespace classic {

// Replaces Chromium's inner pages by the ones in classic/eras/<era>/pages/:
// the folder "history" becomes chrome://history. A name Chromium doesn't have
// becomes a new page. Call it after all of Chromium's pages are registered.
void RegisterClassicPages();

// After a change to the era's files: adds new pages, and gives those that are
// gone back to Chromium.
void UpdateClassicPages();

}  // namespace classic

#endif  // CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_PAGES_H_
