// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_CLASSIC_ONE_FILE_PAGE_H_
#define UI_CLASSIC_ONE_FILE_PAGE_H_

#include <string>

#include "base/files/file_path.h"

namespace classic {

// index.html with the pictures, scripts and styles from the same folder put
// into it. An error page has no address to load them from.
std::string OneFilePage(const base::FilePath& folder);

// The same for just a style sheet, like "player.css". Empty if it isn't there.
std::string OneFileStyle(const base::FilePath& folder, const std::string& name);

}  // namespace classic

#endif  // UI_CLASSIC_ONE_FILE_PAGE_H_
