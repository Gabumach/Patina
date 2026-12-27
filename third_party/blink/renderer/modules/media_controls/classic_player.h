// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef THIRD_PARTY_BLINK_RENDERER_MODULES_MEDIA_CONTROLS_CLASSIC_PLAYER_H_
#define THIRD_PARTY_BLINK_RENDERER_MODULES_MEDIA_CONTROLS_CLASSIC_PLAYER_H_

#include "third_party/blink/public/web/modules/media_controls/web_classic_player.h"
#include "third_party/blink/renderer/platform/wtf/text/wtf_string.h"

namespace blink {

// What the browser sent. Nearly everything about an old player is in its CSS;
// the code here and at every IsClassicPlayer() is what CSS can't do.
const WebClassicPlayer& ClassicPlayer();

// False: Chromium's own player.
bool IsClassicPlayer();

// `duration`: some eras choose the number of digits by the whole length.
String ClassicFormatTime(double time, double duration);

}  // namespace blink

#endif  // THIRD_PARTY_BLINK_RENDERER_MODULES_MEDIA_CONTROLS_CLASSIC_PLAYER_H_
