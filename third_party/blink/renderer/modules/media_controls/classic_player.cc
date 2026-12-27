// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "third_party/blink/renderer/modules/media_controls/classic_player.h"

#include <cmath>

#include "base/numerics/safe_conversions.h"
#include "third_party/blink/renderer/core/css/css_default_style_sheets.h"
#include "third_party/blink/renderer/core/page/page.h"
#include "third_party/blink/renderer/platform/wtf/std_lib_extras.h"
#include "third_party/blink/renderer/platform/wtf/text/format.h"
#include "third_party/blink/renderer/platform/wtf/wtf.h"

namespace blink {

namespace {

WebClassicPlayer& Player() {
  DCHECK(IsMainThread());
  DEFINE_STATIC_LOCAL(WebClassicPlayer, player, ());
  return player;
}

}  // namespace

void SetClassicPlayer(const WebClassicPlayer& player) {
  const bool css_changed = Player().css != player.css ||
                           Player().audio_height != player.audio_height;
  Player() = player;
  if (css_changed) {
    // It's made once for all pages of this process. The next page that needs it
    // makes it again.
    CSSDefaultStyleSheets::Instance().ResetMediaControlsStyleSheet();
    Page::PlatformColorsChanged();
  }
}

const WebClassicPlayer& ClassicPlayer() {
  return Player();
}

bool IsClassicPlayer() {
  return !Player().css.IsEmpty();
}

String ClassicFormatTime(double time, double duration) {
  const auto seconds_of = [](double value) {
    return std::isfinite(value) ? base::saturated_cast<int>(std::fabs(value))
                                : 0;
  };
  const int all_seconds = seconds_of(time);
  const int length = seconds_of(duration);
  const int hours = all_seconds / 3600;
  const int minutes = all_seconds / 60 % 60;
  const int seconds = all_seconds % 60;

  if (ClassicPlayer().time_format == 5) {
    // Chrome 5: 00:05, and 1:00:05 from an hour on.
    return hours ? Format("{}:{:02}:{:02}", hours, minutes, seconds)
                 : Format("{:02}:{:02}", minutes, seconds);
  }
  // Chrome 25: 0:05, or 00:05 if it's 10 minutes long, or 0:00:05 if it's an
  // hour long. So the text doesn't get wider while it plays.
  if (hours || length >= 3600) {
    return Format("{}:{:02}:{:02}", hours, minutes, seconds);
  }
  return length >= 600 ? Format("{:02}:{:02}", minutes, seconds)
                       : Format("{}:{:02}", minutes, seconds);
}

}  // namespace blink
