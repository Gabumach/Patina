// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_CLASSIC_ERA_CLASSIC_PLAYER_H_
#define CHROME_BROWSER_UI_CLASSIC_ERA_CLASSIC_PLAYER_H_

#include "chrome/common/renderer_configuration.mojom.h"

namespace classic {

// The era's <audio controls> and <video controls>: its CSS with the pictures in
// it, and a few numbers. A page's process can't ask classic::Numbers() or read
// an era's files, so RendererUpdater sends it this when the process starts.
// Blink does the rest: modules/media_controls/classic_player.h.
chrome::mojom::ClassicPlayerPtr GetClassicPlayer();

// Sends it again to every page, after the era's files changed.
void UpdateClassicPlayers();

}  // namespace classic

#endif  // CHROME_BROWSER_UI_CLASSIC_ERA_CLASSIC_PLAYER_H_
