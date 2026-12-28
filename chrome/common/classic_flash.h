// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_COMMON_CLASSIC_FLASH_H_
#define CHROME_COMMON_CLASSIC_FLASH_H_

#include <vector>

#include "base/command_line.h"
#include "content/public/common/webplugininfo.h"

namespace classic {

// The Flash Player for Chrome ("Pepper") that's installed in Windows, like
// Clean Flash. --ppapi-flash-path= and --ppapi-flash-version= use another one.

// The identifier of Flash, as in PluginMetadata.
inline constexpr char kFlashIdentifier[] = "adobe-flash-player";

// "Always run on this site" in the menu of Flash that waits for a click. After
// the ones in chrome/renderer/custom_menu_commands.h.
inline constexpr int kAlwaysRunFlashCommand = 100;

// Adds it to the plugins that there are, also when it's turned off. Whether it
// may run is decided in the browser, see chrome/browser/plugins/flash_sites.h.
void AddFlash(std::vector<content::WebPluginInfo>* plugins);

// Tells the process of a page, which can't look for it, where it is.
void AppendFlashSwitches(base::CommandLine* command_line);

bool IsFlash(const content::WebPluginInfo& plugin);

}  // namespace classic

#endif  // CHROME_COMMON_CLASSIC_FLASH_H_
