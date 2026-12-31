// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The look that's chosen while installing: saved as chrome://flags/#classic-era
// would, in the browser's "Local State" file.
#ifndef CHROME_INSTALLER_SETUP_CLASSIC_ERA_CHOICE_H_
#define CHROME_INSTALLER_SETUP_CLASSIC_ERA_CHOICE_H_

#include <string>

namespace base {
class CommandLine;
class FilePath;
}  // namespace base

namespace installer {

// The shortcuts for a new installation.
struct ClassicShortcuts {
  bool on_desktop = true;
  bool in_start_menu = true;
  std::wstring name;  // "Google Chrome". Empty: "Patina".
};
// What CreateOrUpdateShortcuts() uses. It runs in another setup.exe, which gets
// it on the command line.
ClassicShortcuts& GetClassicShortcuts();
void AppendClassicShortcutSwitches(base::CommandLine& command_line);
// "chrome" -> "Google Chrome". Empty if there's another program's shortcut with
// that name, which would be overwritten.
std::wstring GetShortcutName(const std::string& brand);

// Without a choice: Chrome 47, see kDefaultEra in ui/classic/classic_era.cc.
inline constexpr char kDefaultClassicEra[] = "47";

// The browser may not be running. What else is in the file stays as it is.
std::string ReadClassicEra(const base::FilePath& user_data_dir);
// The name and the logo: "chromium", "chrome", or "" for the usual ones.
std::string ReadClassicBrand(const base::FilePath& user_data_dir);
bool SaveClassicLook(const base::FilePath& user_data_dir,
                     const std::string& era,
                     const std::string& brand);

}  // namespace installer

#endif  // CHROME_INSTALLER_SETUP_CLASSIC_ERA_CHOICE_H_
