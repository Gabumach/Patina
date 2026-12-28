// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_CLASSIC_BRAND_H_
#define UI_CLASSIC_BRAND_H_

#include <string>
#include <string_view>

#include "base/component_export.h"
#include "base/containers/span.h"
#include "base/files/file_path.h"

namespace classic {

// The name and the logo, everywhere: texts, pictures, pages, the window's icon.
enum class Brand {
  kChromium,
  kChrome,
};

// --classic-brand=chrome or chromium. Without it, what the era says ("brand" in
// its era.json), and else Chromium.
inline constexpr char kBrandSwitch[] = "classic-brand";

COMPONENT_EXPORT(UI_CLASSIC) Brand GetBrand();
// A name of the era's own, instead of those two:
//   "brand": {"name": "Lagoon", "long_name": "Lagoon Browser"}
// GetBrand() is kChromium then.
struct COMPONENT_EXPORT(UI_CLASSIC) OwnBrand {
  std::u16string long_name;
  std::u16string short_name;
  // classic/eras/<era>/brand. A picture in here replaces the one with the same
  // name in every page, and product_logo_16.png and so on in the browser.
  base::FilePath folder;

  friend bool operator==(const OwnBrand&, const OwnBrand&) = default;
};
// Null for Chromium and Chrome. Stays in memory.
COMPONENT_EXPORT(UI_CLASSIC) const OwnBrand* GetOwnBrand();
// Tells the names to other processes: "Lagoon|Lagoon Browser".
inline constexpr char kBrandNameSwitch[] = "classic-brand-name";

// For LoadEra().
void SetBrand(Brand brand, const OwnBrand* own);
// "chrome" or "chromium" -> `brand`. False for something else.
bool ParseBrand(std::string_view name, Brand& brand);

// "Google Chrome" or "Chromium", like IDS_PRODUCT_NAME.
COMPONENT_EXPORT(UI_CLASSIC) std::u16string_view LongName();
// "Chrome" or "Chromium", like IDS_SHORT_PRODUCT_NAME.
COMPONENT_EXPORT(UI_CLASSIC) std::u16string_view ShortName();

// Every text of the browser goes through this, see ResourceBundle. "Google
// Chromium" in a text of ours means LongName().
COMPONENT_EXPORT(UI_CLASSIC)
std::u16string PutBrandInText(int resource_id, std::u16string text);

// The texts that say "Google Chrome" in Chrome and not just "Chrome", and those
// that never change. Both sorted, and they have to stay in memory.
COMPONENT_EXPORT(UI_CLASSIC)
void SetBrandTexts(base::span<const int> long_name,
                   base::span<const int> never);

// $brand{long} and $brand{short} in the files of a page.
COMPONENT_EXPORT(UI_CLASSIC) std::string PutBrandInPage(std::string text);

// logo.png -> logo.chrome.png or logo.chromium.png, if there's one for this
// brand.
COMPONENT_EXPORT(UI_CLASSIC)
base::FilePath FileForBrand(const base::FilePath& file);
// Whether it's such a file, for any brand.
COMPONENT_EXPORT(UI_CLASSIC) bool IsFileOfBrand(const base::FilePath& file);

}  // namespace classic

#endif  // UI_CLASSIC_BRAND_H_
