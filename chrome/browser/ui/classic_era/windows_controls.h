// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_CLASSIC_ERA_WINDOWS_CONTROLS_H_
#define CHROME_BROWSER_UI_CLASSIC_ERA_WINDOWS_CONTROLS_H_

#include "chrome/common/renderer_configuration.mojom.h"

namespace classic {

// Has Windows draw every button, checkbox, slider and so on once, the way its
// theme looks now. Old Chrome let the page's own process do that, every time.
// But today that process isn't allowed to use Windows' drawing functions, so it
// gets these pictures and stretches them, like Windows itself does.
// Without a Windows theme there are no pictures.
void AddWindowsControls(chrome::mojom::ClassicControls& controls);

}  // namespace classic

#endif  // CHROME_BROWSER_UI_CLASSIC_ERA_WINDOWS_CONTROLS_H_
