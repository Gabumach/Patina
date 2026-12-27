// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_FLAGS_LOOK_FLAGS_H_
#define CHROME_BROWSER_UI_WEBUI_FLAGS_LOOK_FLAGS_H_

#include <string_view>

namespace flags_ui {
class FlagsStorage;
}

namespace classic {

// #classic-era, #classic-brand, #window-frame #classic-avatar and
// #classic-menus don't need a restart. Saves it without asking for one. False:
// it's another flag.
bool SetLookFlag(flags_ui::FlagsStorage& storage,
                 std::string_view name,
                 bool enable);

// Shows the look that these flags say.
void ShowLookFlags(const flags_ui::FlagsStorage& storage);

}  // namespace classic

#endif  // CHROME_BROWSER_UI_WEBUI_FLAGS_LOOK_FLAGS_H_
