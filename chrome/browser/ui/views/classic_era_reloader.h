// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_CLASSIC_ERA_RELOADER_H_
#define CHROME_BROWSER_UI_VIEWS_CLASSIC_ERA_RELOADER_H_

namespace classic {

// Shows changes to the files in classic/eras right away, in all windows: numbers,
// colors, pictures and pages. Call it once, when the browser is running. Does
// nothing in a chrome.exe without that folder.
void StartEraReloader();

}  // namespace classic

#endif  // CHROME_BROWSER_UI_VIEWS_CLASSIC_ERA_RELOADER_H_
