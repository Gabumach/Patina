// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_CLASSIC_CLASSIC_ERA_H_
#define UI_CLASSIC_CLASSIC_ERA_H_

#include <string>

#include "base/component_export.h"
#include "ui/classic/era_numbers.h"

namespace classic {

// The Chrome version to look like. The value is the version number.
enum class Era {
  kChrome5 = 5,
  kChrome25 = 25,
  kChrome47 = 47,
  kChrome66 = 66,  // Material Design 1, Chrome 53 to 68.
};

// --classic-era=25. Without it, or with a number we don't have: Chrome 47.
inline constexpr char kEraSwitch[] = "classic-era";

// The era this browser was started with. An era that's made of files
// (era_files.h) gives the built-in one it's based on.
COMPONENT_EXPORT(UI_CLASSIC) Era GetEra();

// The numbers of that era. They can change while running, when you change the
// era's files: ask again every time, or in OnThemeChanged() if you keep one.
COMPONENT_EXPORT(UI_CLASSIC) const EraNumbers& Numbers();

// Pictures. The code always asks for Chrome 5's picture, and gets the era's own
// version of it if it has one: see era_pictures.cc.
COMPONENT_EXPORT(UI_CLASSIC) int PictureForEra(int resource_id);
// The PNG from an era's "pictures" folder, or null.
COMPONENT_EXPORT(UI_CLASSIC) const std::string* PictureFile(int resource_id);
// `resource_id`, or for a PNG from a file a number that's different for every
// version of that file. For whoever keeps pictures.
COMPONENT_EXPORT(UI_CLASSIC) int PictureCacheKey(int resource_id);

// The HTML of "ssl-error", "malware" or "net-error" from an era's "pages"
// folder, or null: then it's a built-in page. Empty: Chromium's own.
COMPONENT_EXPORT(UI_CLASSIC)
const std::string* ErrorPageFile(const std::string& name);

// The CSS of the player for <audio> and <video> from an era's "pages/player"
// folder, or null: then it's a built-in one. Empty: Chromium's own.
COMPONENT_EXPORT(UI_CLASSIC) const std::string* PlayerFile();

// The same for the CSS of form controls from "pages/controls".
COMPONENT_EXPORT(UI_CLASSIC) const std::string* ControlsFile();

// Each in its own file.
extern const EraNumbers kChrome5Numbers;
extern const EraNumbers kChrome25Numbers;
extern const EraNumbers kChrome47Numbers;
extern const EraNumbers kChrome66Numbers;

}  // namespace classic

#endif  // UI_CLASSIC_CLASSIC_ERA_H_
