// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_CLASSIC_ERA_CLASSIC_CONTROLS_H_
#define CHROME_BROWSER_UI_CLASSIC_ERA_CLASSIC_CONTROLS_H_

#include "chrome/common/renderer_configuration.mojom.h"

namespace classic {

// Buttons, text fields, checkboxes, scrollbars and so on in web pages: pictures
// of how Windows draws them, and the CSS that was different. Like the player,
// they're sent to every page process when it starts.
chrome::mojom::ClassicControlsPtr GetClassicControls();

// Sends them to all pages again if they're not the same anymore. Happens by
// itself when Windows' theme changes.
void UpdateClassicControls();

}  // namespace classic

#endif  // CHROME_BROWSER_UI_CLASSIC_ERA_CLASSIC_CONTROLS_H_
