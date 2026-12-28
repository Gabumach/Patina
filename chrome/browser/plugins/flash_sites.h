// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_PLUGINS_FLASH_SITES_H_
#define CHROME_BROWSER_PLUGINS_FLASH_SITES_H_

class PrefRegistrySimple;
class PrefService;

namespace url {
class Origin;
}

// Which sites may run Flash. #classic-flash in chrome://flags turns it on.
namespace classic {

// A dictionary: "https://example.com" to true or false.
inline constexpr char kFlashSitesPref[] = "classic.flash_sites";

enum class FlashAccess {
  kOff,
  kClick,  // Shows the puzzle piece.
  kRun,
};

void RegisterFlashPrefs(PrefRegistrySimple* registry);

// `site` is the page in the tab, not the frame that Flash is in.
FlashAccess GetFlashAccess(const PrefService& prefs, const url::Origin& site);

// "Always run on this site"
void AlwaysRunFlash(PrefService& prefs, const url::Origin& site);

}  // namespace classic

#endif  // CHROME_BROWSER_PLUGINS_FLASH_SITES_H_
