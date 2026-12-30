// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_CLASSIC_ERA_FILES_H_
#define UI_CLASSIC_ERA_FILES_H_

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "base/component_export.h"
#include "base/files/file_path.h"
#include "ui/classic/brand.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/classic/menus.h"
#include "ui/classic/look.h"

namespace classic {

// Eras and pages that are just files, no C++. See classic/README.md.
//
//   classic/eras/47/era.json          numbers, yes/no choices, colors
//   classic/eras/47/pictures/*.png    pictures
//   classic/eras/47/pages/history/    replaces chrome://history
//   classic/eras/47/pages/ssl-error/  replaces an error page
//   classic/eras/47/pages/player/     replaces the player for <audio> and
//                                     <video>
//   classic/eras/47/pages/controls/   replaces the CSS of buttons, text fields
//                                     and so on

// Everything that makes up an era.
struct COMPONENT_EXPORT(UI_CLASSIC) EraData {
  EraData();
  EraData(const EraData&) = delete;
  EraData& operator=(const EraData&) = delete;
  ~EraData();

  // As in the switch: "5", "47".
  std::string name;
  // All the names there are.
  std::vector<std::string> all_eras;
  // The built-in era it's based on in the end.
  Era built_in;
  EraNumbers numbers;
  // "brand" in era.json, unless there's a switch.
  Brand brand = Brand::kChromium;
  std::optional<OwnBrand> own_brand;
  // Not from a file: only from the switches and flags.
  WindowFrame frame = WindowFrame::kWindows10;
  AvatarChoice avatar = AvatarChoice::kAsInEra;
  // "old", "native", "modern", or something else for what the numbers say.
  std::string menus;
  // "icon", "bubble", "none", or something else for what the numbers say.
  std::string zoom;
  // "windows", "modern", and "always", "never". The same.
  std::string tooltips;
  std::string notifications;
  std::string pdf;
  std::string tab_preview;
  // The old developer tools: classic/devtools/66 and so on. Empty for today's.
  base::FilePath devtools;
  // This era's folder, then those of the eras it's based on.
  std::vector<base::FilePath> folders;
  // The pages to replace: "history" -> the folder with its index.html. An era
  // without its own page uses the one of the era it's based on.
  std::map<std::string, base::FilePath> pages;
  // Pages that are another era's, see Look::pages: "classic-ntp", "incognito",
  // "ssl-error" -> that era. Never the ones that are our own.
  std::map<std::string, std::shared_ptr<EraData>> page_eras;
  // Error pages, which have no address of their own: "ssl-error", "malware" and
  // "net-error" -> their HTML with everything in it. Empty for a folder without
  // an index.html: Chromium's own page.
  std::map<std::string, std::string> error_pages;
  // The CSS of "player", with its pictures in it. Empty for a folder without a
  // player.css: Chromium's own player.
  std::optional<std::string> player;
  // The same for "controls" and controls.css.
  std::optional<std::string> controls;
  // Changes when any file of the page does. For all kinds.
  std::map<std::string, std::string> page_versions;
  // Chrome 5's picture -> the era's own.
  std::map<int, int> pictures;
  // The same with a PNG from the "pictures" folder.
  std::map<int, std::string> picture_files;
  // Filled in by UseEra(), see PictureCacheKey().
  std::map<int, int> picture_file_keys;
  // See translations.h. The texts of the browser by name, as they're in the
  // file, and by number. The second list comes from LoadEraWithPictures().
  std::map<std::string, std::u16string> named_texts;
  std::map<int, std::u16string> texts;
  // The texts of the old pages: English -> the browser's language.
  std::map<std::string, std::string> page_texts;
  // menus.json, see menus.h. The nearest era that has the menu.
  std::map<std::string, EraMenu> menu_lists;
  // Mistakes in the files.
  std::vector<std::string> problems;
  // Those in menus.json. A menu works without the wrong item, so nobody has to
  // be told when the browser starts. chrome://eras shows them.
  std::vector<std::string> menu_problems;
  // What the menus of the era's own file don't have.
  std::vector<std::string> menu_notes;
};

// The names that `error_pages` can have.
inline constexpr const char* kErrorPages[] = {"ssl-error", "malware",
                                              "net-error"};

// The page for chrome://settings. Its own host, because the pages below
// chrome://settings stay Chromium's.
inline constexpr char kClassicSettingsHost[] = "classic-settings";

// The old new tab page.
inline constexpr char kClassicNtpPage[] = "classic-ntp";
// chrome://apps: apps.html in the folder of a new tab page. Its own host,
// because the new tab page can be another era's.
inline constexpr char kClassicAppsHost[] = "classic-apps";
// The new tab page of incognito windows. Has no files: only in `page_eras`.
inline constexpr char kIncognitoPage[] = "incognito";

// The name of the folder with the player for <audio> and <video>.
inline constexpr char kPlayerPage[] = "player";
// And the one with the CSS of form controls.
inline constexpr char kControlsPage[] = "controls";

// Reads the era's files, except for the pictures: LoadEraWithPictures() in
// era_pictures.h does both. On any thread that may read files.
COMPONENT_EXPORT(UI_CLASSIC) std::unique_ptr<EraData> LoadEra();

// From now on, this is the era. The one before stays in memory, because someone
// can still be looking at it. Eras are small, and this only happens when you
// change a file.
COMPONENT_EXPORT(UI_CLASSIC) void UseEra(std::unique_ptr<EraData> era);

// The one we're using.
COMPONENT_EXPORT(UI_CLASSIC) const EraData& CurrentEra();

// The era that a page is from. Its files, texts and so on belong together. One
// that was in use stays in memory, like UseEra() says.
COMPONENT_EXPORT(UI_CLASSIC) const EraData& EraForPage(const std::string& page);

// The folder with all eras, to watch for changes.
COMPONENT_EXPORT(UI_CLASSIC) base::FilePath ErasFolder();

// classic/translations, see translations.h.
COMPONENT_EXPORT(UI_CLASSIC) base::FilePath TranslationsFolder();

// Null in other processes, and before the first UseEra().
const EraData* CurrentEraIfAny();

}  // namespace classic

#endif  // UI_CLASSIC_ERA_FILES_H_
