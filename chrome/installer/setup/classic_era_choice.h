// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The look that's chosen while installing: saved as chrome://flags/#classic-era
// would, in the browser's "Local State" file.
#ifndef CHROME_INSTALLER_SETUP_CLASSIC_ERA_CHOICE_H_
#define CHROME_INSTALLER_SETUP_CLASSIC_ERA_CHOICE_H_

#include <string>

namespace base {
class FilePath;
}

namespace installer {

// Without a choice: Chrome 47, see kDefaultEra in ui/classic/classic_era.cc.
inline constexpr char kDefaultClassicEra[] = "47";

// The browser may not be running. What else is in the file stays as it is.
std::string ReadClassicEra(const base::FilePath& user_data_dir);
bool SaveClassicEra(const base::FilePath& user_data_dir,
                    const std::string& era);

}  // namespace installer

#endif  // CHROME_INSTALLER_SETUP_CLASSIC_ERA_CHOICE_H_
