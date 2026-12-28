// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_BROWSING_DATA_CLASSIC_CLEAR_DATA_H_
#define CHROME_BROWSER_BROWSING_DATA_CLASSIC_CLEAR_DATA_H_

#include <string>
#include <vector>

#include "base/functional/callback_forward.h"

class Profile;

namespace classic {

// "Obliterate the following items": for the old windows and pages. `items` are
// the settings of the checkboxes that are on, like
// "browser.clear_data.browsing_history"; others are ignored. `period` is a
// browsing_data::TimePeriod. Unlike today's dialog, it still knows passwords.
void ClearData(Profile* profile,
               const std::vector<std::string>& items,
               int period,
               base::OnceClosure done);

}  // namespace classic

#endif  // CHROME_BROWSER_BROWSING_DATA_CLASSIC_CLEAR_DATA_H_
