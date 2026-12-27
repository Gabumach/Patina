// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef THIRD_PARTY_BLINK_PUBLIC_WEB_MODULES_MEDIA_CONTROLS_WEB_CLASSIC_PLAYER_H_
#define THIRD_PARTY_BLINK_PUBLIC_WEB_MODULES_MEDIA_CONTROLS_WEB_CLASSIC_PLAYER_H_

#include "third_party/blink/public/platform/web_common.h"
#include "third_party/blink/public/platform/web_string.h"

namespace blink {

// How <audio controls> and <video controls> look like in an old Chrome. A
// page's process can't read files, so the browser sends this: see
// chrome/browser/ui/classic_era/classic_player.h.
struct WebClassicPlayer {
  // Replaces mediaControls.css. Empty: Chromium's own player.
  WebString css;
  // The numbers from ui/classic/era_numbers.h: player_time_format and so on.
  int audio_height = 0;
  int time_format = 0;
  int time_min_width = 0;
  bool hides_under_still_mouse = true;
};

// On the main thread. Pages that are already open change with it.
BLINK_MODULES_EXPORT void SetClassicPlayer(const WebClassicPlayer& player);

}  // namespace blink

#endif  // THIRD_PARTY_BLINK_PUBLIC_WEB_MODULES_MEDIA_CONTROLS_WEB_CLASSIC_PLAYER_H_
