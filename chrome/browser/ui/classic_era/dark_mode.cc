// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/classic_era/dark_mode.h"

#include "ui/classic/classic_era.h"
#include "ui/native_theme/native_theme.h"

namespace classic {

void UpdateDarkMode() {
  // What --force-dark-mode says, if it's there.
  static const auto from_command_line =
      ui::NativeTheme::GetPreferredColorSchemeOverride();
  if (Numbers().dark_mode) {
    ui::NativeTheme::SetPreferredColorSchemeOverride(from_command_line);
  } else {
    ui::NativeTheme::SetPreferredColorSchemeOverride(
        ui::NativeTheme::PreferredColorScheme::kLight);
  }
}

}  // namespace classic
