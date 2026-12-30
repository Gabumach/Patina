// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_CLASSIC_ERA_TEXT_NAMES_H_
#define CHROME_BROWSER_UI_CLASSIC_ERA_TEXT_NAMES_H_

#include <optional>
#include <string_view>

namespace classic {

// "IDS_NEW_TAB_TITLE" -> its number, for the files of an era.
std::optional<int> FindTextId(std::string_view name);

}  // namespace classic

#endif  // CHROME_BROWSER_UI_CLASSIC_ERA_TEXT_NAMES_H_
