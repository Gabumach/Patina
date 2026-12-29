// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The texts in other languages, or just in other words. They're in files, and a
// saved file shows up right away:
//
//   classic/translations/de.json              for all eras
//   classic/eras/47/translations/de.json      only for this one, on top of that
//
//   {
//     "IDS_CLASSIC_CREATE_SHORTCUTS": "&Verknüpfungen erstellen...",
//     "Search history": "Verlauf durchsuchen"
//   }
//
// IDS_...: any text of the browser itself, by its name in Chromium's source.
// Everything else: the English text of an old page, exactly as it's there.

#ifndef UI_CLASSIC_TRANSLATIONS_H_
#define UI_CLASSIC_TRANSLATIONS_H_

#include <string>
#include <string_view>

#include "base/component_export.h"
#include "base/files/file_path.h"

namespace classic {

struct EraData;

// For LoadEra(): reads the files of the browser's language.
void LoadTranslations(const base::FilePath& classic_folder, EraData& era);

// The era's text for a resource, or null for Chromium's own.
const std::u16string* TextForEra(int resource_id);

// `era` is the one that the page is from, see EraForPage(). Without it: ours.

// A text of an old page. English if there's no other.
COMPONENT_EXPORT(UI_CLASSIC)
std::string TranslatePageText(std::string_view english,
                              const EraData* era = nullptr);

// The same for every part of `html` between <!--translate--> and
// <!--/translate-->. Tags can be in there.
COMPONENT_EXPORT(UI_CLASSIC)
std::string TranslateHtml(std::string_view html, const EraData* era = nullptr);

// A script for pages: T('Search history'), T.all({...}) for a whole list and
// T.page(element) for the texts that are in the HTML already.
COMPONENT_EXPORT(UI_CLASSIC)
std::string TranslationsScript(const EraData* era = nullptr);

}  // namespace classic

#endif  // UI_CLASSIC_TRANSLATIONS_H_
