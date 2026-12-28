// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/plugins/flash_sites.h"

#include <optional>
#include <string>

#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"
#include "ui/classic/look.h"
#include "url/origin.h"

namespace classic {

void RegisterFlashPrefs(PrefRegistrySimple* registry) {
  registry->RegisterDictionaryPref(kFlashSitesPref);
}

FlashAccess GetFlashAccess(const PrefService& prefs, const url::Origin& site) {
  const FlashChoice choice = GetFlashChoice();
  if (choice == FlashChoice::kOff) {
    return FlashAccess::kOff;
  }
  if (!site.opaque()) {
    if (const std::optional<bool> run =
            prefs.GetDict(kFlashSitesPref).FindBool(site.Serialize())) {
      return *run ? FlashAccess::kRun : FlashAccess::kClick;
    }
  }
  return choice == FlashChoice::kAlways ? FlashAccess::kRun
                                        : FlashAccess::kClick;
}

void AlwaysRunFlash(PrefService& prefs, const url::Origin& site) {
  if (!site.opaque()) {
    ScopedDictPrefUpdate(&prefs, kFlashSitesPref)->Set(site.Serialize(), true);
  }
}

}  // namespace classic
