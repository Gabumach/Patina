// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_CLASSIC_SAVE_MEMORY_H_
#define CHROME_BROWSER_CLASSIC_SAVE_MEMORY_H_

#include <vector>

#include "base/feature_list.h"

class PrefService;

namespace classic {

// chrome://flags/#360ee-optimizations
inline constexpr char kSaveMemorySwitch[] = "360ee-optimizations";

// With the flag on: turns on what Chromium has for saving memory and CPU, but
// doesn't use by itself, and Memory Saver unless the settings say otherwise.
void SetUpSaveMemory(
    PrefService* local_state,
    std::vector<base::FeatureList::FeatureOverrideInfo>& overrides);

}  // namespace classic

#endif  // CHROME_BROWSER_CLASSIC_SAVE_MEMORY_H_
