// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_WIN_CLASSIC_INSTALL_NAME_H_
#define CHROME_BROWSER_WIN_CLASSIC_INSTALL_NAME_H_

#include <string>

#include "base/strings/string_util.h"

// For texts about the program in Windows (shortcuts, uninstalling): the name
// it's installed under, see TEXT_REPLACEMENTS in create_installer_string_rc.py.
inline std::u16string WithInstallName(std::u16string text) {
  base::ReplaceSubstringsAfterOffset(&text, 0, u"Chromium", u"GabuChrome");
  return text;
}

#endif  // CHROME_BROWSER_WIN_CLASSIC_INSTALL_NAME_H_
