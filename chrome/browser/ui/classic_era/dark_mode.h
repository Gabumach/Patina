// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_CLASSIC_ERA_DARK_MODE_H_
#define CHROME_BROWSER_UI_CLASSIC_ERA_DARK_MODE_H_

namespace classic {

// Without "dark_mode" in the era, Windows' dark mode doesn't count: everything
// is light, and pages hear that the user likes light ones. Call it at the start
// and when the era changes. Chrome's own light/dark setting is handled in
// ThemeService::GetBrowserColorScheme().
void UpdateDarkMode();

}  // namespace classic

#endif  // CHROME_BROWSER_UI_CLASSIC_ERA_DARK_MODE_H_
