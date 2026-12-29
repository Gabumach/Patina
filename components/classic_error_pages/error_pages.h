// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef COMPONENTS_CLASSIC_ERROR_PAGES_ERROR_PAGES_H_
#define COMPONENTS_CLASSIC_ERROR_PAGES_ERROR_PAGES_H_

#include <string>
#include <string_view>

#include "base/values.h"

namespace classic {

// The era's own error page, everything in one piece of HTML: "ssl-error",
// "malware" or "net-error". It comes from eras/47/pages/ssl-error/ or else from
// components/resources/classic/. Empty: use 156's own page.
std::string ErrorPage(std::string_view name);

// The same for a warning, by what 156 wants to tell with it. Adds to `data`
// what old pages said and 156's don't.
std::string WarningPage(const std::u16string& host, base::DictValue& data);

// For AlternativeErrorPageOverrideInfo, to get "net-error" to the process that
// shows it: only the browser's own process knows the era.
inline constexpr char kNetErrorPageKey[] = "classicPage";
inline constexpr char kProductKey[] = "classicProduct";
inline constexpr char kBrandKey[] = "classicBrand";  // "chrome", "chromium", ""
base::DictValue NetErrorPageParams();

}  // namespace classic

#endif  // COMPONENTS_CLASSIC_ERROR_PAGES_ERROR_PAGES_H_
