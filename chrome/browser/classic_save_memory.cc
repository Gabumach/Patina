// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/classic_save_memory.h"

#include "base/command_line.h"
#include "base/values.h"
#include "components/performance_manager/public/features.h"
#include "components/performance_manager/public/user_tuning/prefs.h"
#include "components/prefs/pref_service.h"
#include "content/public/common/content_features.h"
#include "third_party/blink/public/common/features.h"

namespace classic {

void SetUpSaveMemory(
    PrefService* local_state,
    std::vector<base::FeatureList::FeatureOverrideInfo>& overrides) {
  if (!base::CommandLine::ForCurrentProcess()->HasSwitch(kSaveMemorySwitch)) {
    return;
  }

  namespace pm = performance_manager;
  for (const base::Feature* feature : {
           // Tabs in the background stop, except the last few used ones and
           // those that play, call, notify...
           &pm::features::kInfiniteTabsFreezing,
           // Stopped tabs clean up once and give their memory back to Windows
           // (memory_purge_manager.cc).
           &blink::features::kMemoryPurgeOnFreeze,
           &blink::features::kMemoryPurgeOnFreezeLimit,
           // Small frames from other sites, mostly ads, get fewer timers.
           &blink::features::kThrottleUnimportantFrameTimers,
       }) {
    overrides.emplace_back(std::cref(*feature),
                           base::FeatureList::OVERRIDE_ENABLE_FEATURE);
  }
  // No empty process waiting for the next tab.
  overrides.emplace_back(std::cref(features::kSpareRendererForSitePerProcess),
                         base::FeatureList::OVERRIDE_DISABLE_FEATURE);

  // Tabs that weren't used for hours are unloaded.
  local_state->SetDefaultPrefValue(
      pm::user_tuning::prefs::kMemorySaverModeState,
      base::Value(static_cast<int>(
          pm::user_tuning::prefs::MemorySaverModeState::kEnabled)));
}

}  // namespace classic
