// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_COLOR_CLASSIC_OMNIBOX_COLOR_MIXER_H_
#define CHROME_BROWSER_UI_COLOR_CLASSIC_OMNIBOX_COLOR_MIXER_H_

namespace ui {
class ColorProvider;
struct ColorProviderKey;
}  // namespace ui

// Chrome 5's colors for the address bar and its suggestion list. Added after
// all of 156's mixers, so that these win.
void AddClassicOmniboxColorMixer(ui::ColorProvider* provider,
                                 const ui::ColorProviderKey& key);

#endif  // CHROME_BROWSER_UI_COLOR_CLASSIC_OMNIBOX_COLOR_MIXER_H_
