// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_WIN_CLASSIC_SHORTCUTS_H_
#define CHROME_BROWSER_WIN_CLASSIC_SHORTCUTS_H_

#include "base/files/file_path.h"

// Gives our shortcuts on the desktop, in the Start menu and on the taskbar the
// logo of the look in use, and the name that was chosen in #classic-brand:
// "Patina", "Chromium" or "Google Chrome". Returns at once, it's done a bit
// later on another thread.
//
// Only shortcuts that open this chrome.exe are touched, and only in an
// installed Patina. A name or an icon that somebody else has given them stays.
void UpdateClassicShortcuts();

// The logo of the look in use as an .ico file. Writes it if it's not there yet,
// so not on the UI thread. Empty if that fails.
base::FilePath GetClassicIconFile(const base::FilePath& user_data_dir);

#endif  // CHROME_BROWSER_WIN_CLASSIC_SHORTCUTS_H_
