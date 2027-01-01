// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/classic/classic_era.h"

#include <atomic>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/command_line.h"
#include "base/containers/contains.h"
#include "base/files/file_enumerator.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/hash/hash.h"
#include "base/json/json_reader.h"
#include "base/logging.h"
#include "base/no_destructor.h"
#include "base/path_service.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_split.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "ui/classic/era_files.h"
#include "ui/classic/look.h"
#include "ui/classic/menus.h"
#include "ui/classic/one_file_page.h"
#include "ui/classic/translations.h"

namespace classic {

namespace {

// A folder to use instead of the usual "classic" one, for tests.
constexpr char kFilesSwitch[] = "classic-files";

// The "classic" folder in the source code. Only for our own builds: change a file
// there, and no build is needed. A chrome.exe that's somewhere else doesn't find
// it and has just the built-in eras.
base::FilePath FilesFolder() {
  const auto* command_line = base::CommandLine::ForCurrentProcess();
  if (command_line->HasSwitch(kFilesSwitch)) {
    return command_line->GetSwitchValuePath(kFilesSwitch);
  }
  base::FilePath exe;
  base::PathService::Get(base::DIR_EXE, &exe);
  // Installed: next to the "Application" folder, see
  // chrome/installer/setup/classic_files.h.
  const base::FilePath installed = exe.DirName().AppendASCII("classic");
  static const bool is_installed =
      base::PathExists(installed.AppendASCII("installed.txt"));
  if (is_installed) {
    return installed;
  }
  return exe.DirName().DirName().AppendASCII("classic");  // From out/Default.
}

// Without the switch or the flag.
constexpr char kDefaultEra[] = "47";

std::optional<Era> BuiltInEra(std::string_view name) {
  int version = 0;
  if (base::StringToInt(name, &version)) {
    switch (static_cast<Era>(version)) {
      case Era::kChrome5:
      case Era::kChrome25:
      case Era::kChrome47:
      case Era::kChrome66:
        return static_cast<Era>(version);
    }
  }
  return std::nullopt;
}

const EraNumbers& BuiltInNumbers(Era era) {
  switch (era) {
    case Era::kChrome5:
      return kChrome5Numbers;
    case Era::kChrome25:
      return kChrome25Numbers;
    case Era::kChrome47:
      return kChrome47Numbers;
    case Era::kChrome66:
      return kChrome66Numbers;
  }
}

// "#RRGGBB", or "#AARRGGBB" for a color you can see through.
std::optional<uint32_t> ParseColor(const base::Value& value) {
  if (!value.is_string()) {
    return std::nullopt;
  }
  std::string_view text = value.GetString();
  uint32_t color = 0;
  if (!text.starts_with('#') || (text.size() != 7 && text.size() != 9) ||
      !base::HexStringToUInt(text.substr(1), &color)) {
    return std::nullopt;
  }
  return text.size() == 7 ? 0xFF000000 | color : color;
}

// Sets the number called `name`. Returns what's wrong, or nothing.
std::string SetNumber(EraNumbers& numbers,
                      std::string_view name,
                      const base::Value& value) {
#define CLASSIC_NUMBER(member)           \
  if (name == #member) {                 \
    if (!value.is_int()) {               \
      return "has to be a whole number"; \
    }                                    \
    numbers.member = value.GetInt();     \
    return std::string();                \
  }
#define CLASSIC_YES_NO(member)          \
  if (name == #member) {                \
    if (!value.is_bool()) {             \
      return "has to be true or false"; \
    }                                   \
    numbers.member = value.GetBool();   \
    return std::string();               \
  }
#define CLASSIC_COLOR(member)                                \
  if (name == #member) {                                     \
    const std::optional<uint32_t> color = ParseColor(value); \
    if (!color) {                                            \
      return "has to be a color like \"#3366CC\"";           \
    }                                                        \
    numbers.member = *color;                                 \
    return std::string();                                    \
  }
#define CLASSIC_FLOAT(member)                                    \
  if (name == #member) {                                         \
    if (!value.is_double() && !value.is_int()) {                 \
      return "has to be a number";                              \
    }                                                            \
    numbers.member = static_cast<float>(                        \
        value.is_int() ? value.GetInt() : value.GetDouble());    \
    return std::string();                                        \
  }
// Made from era_numbers.h by era_numbers_table.py.
#include "ui/classic/era_numbers_table.inc"
#undef CLASSIC_NUMBER
#undef CLASSIC_YES_NO
#undef CLASSIC_COLOR
#undef CLASSIC_FLOAT
  return "isn't in ui/classic/era_numbers.h";
}

// The era.json in `folder`, or nothing if it has none.
std::optional<base::DictValue> ReadEraJson(const base::FilePath& folder,
                                           EraData& era) {
  const base::FilePath path = folder.AppendASCII("era.json");
  std::string text;
  if (!base::ReadFileToString(path, &text)) {
    return std::nullopt;
  }
  auto json = base::JSONReader::ReadAndReturnValueWithError(
      text,
      base::JSON_PARSE_CHROMIUM_EXTENSIONS | base::JSON_ALLOW_TRAILING_COMMAS);
  if (!json.has_value() || !json->is_dict()) {
    era.problems.push_back(
        path.AsUTF8Unsafe() + ": " +
        (json.has_value() ? "has to start with {" : json.error().ToString()));
    return base::DictValue();
  }
  return std::move(*json).TakeDict();
}

// Something that's different after a change to any of the files in `folder`.
std::string FolderVersion(const base::FilePath& folder) {
  std::string version;
  base::FileEnumerator files(folder, /*recursive=*/true,
                             base::FileEnumerator::FILES);
  for (base::FilePath file = files.Next(); !file.empty(); file = files.Next()) {
    const base::FileEnumerator::FileInfo info = files.GetInfo();
    version += file.AsUTF8Unsafe() + "|" +
               base::NumberToString(info.GetSize()) + "|" +
               base::NumberToString(info.GetLastModifiedTime()
                                        .ToDeltaSinceWindowsEpoch()
                                        .InMicroseconds()) +
               "\n";
  }
  return version;
}

// The era in use. Reading it is safe on every thread: it's never changed, only
// replaced by a new one.
std::atomic<const EraData*> g_era = nullptr;

// The built-in ones and every folder with an era.json. By number, then the ones
// with a name.
std::vector<std::string> AllEras(const base::FilePath& folder) {
  std::set<std::pair<int, std::string>> eras;
  const auto add = [&eras](const std::string& name) {
    int version = 0;
    eras.emplace(base::StringToInt(name, &version)
                     ? version
                     : std::numeric_limits<int>::max(),
                 name);
  };
  add("5");
  add("25");
  add("47");
  add("66");
  base::FileEnumerator folders(folder, /*recursive=*/false,
                               base::FileEnumerator::DIRECTORIES);
  for (base::FilePath era = folders.Next(); !era.empty();
       era = folders.Next()) {
    if (base::PathExists(era.AppendASCII("era.json"))) {
      add(era.BaseName().AsUTF8Unsafe());
    }
  }
  std::vector<std::string> names;
  for (const auto& [version, name] : eras) {
    names.push_back(name);
  }
  return names;
}

}  // namespace

EraData::EraData() : built_in(Era::kChrome47), numbers(kChrome47Numbers) {}
EraData::~EraData() = default;

namespace {

// `is_for_pages`: another one is the era, and only shows some of its pages.
std::unique_ptr<EraData> LoadOneEra(const Look& look, bool is_for_pages) {
  auto loaded = std::make_unique<EraData>();
  EraData& era = *loaded;
  const base::FilePath eras = ErasFolder();

  // From this era down to one that's built in: 58, based on 47, based on 25.
  std::vector<std::pair<base::FilePath, base::DictValue>> files;
  era.frame = ParseWindowFrame(look.frame);
  era.avatar = ParseAvatarChoice(look.avatar);
  era.menus = look.menus;
  era.zoom = look.zoom;
  era.tooltips = look.tooltips;
  era.notifications = look.notifications;
  era.pdf = look.pdf;
  era.tab_preview = look.tab_preview;
  std::string name = look.era;
  if (name.empty()) {
    name = kDefaultEra;
  }
  era.name = name;
  while (true) {
    const base::FilePath folder = eras.AppendASCII(name);
    std::optional<base::DictValue> json;
    if (name.find_first_of("/\\.:") == std::string::npos) {
      json = ReadEraJson(folder, era);
    }
    const std::optional<Era> built_in = BuiltInEra(name);
    if (!json && !built_in) {
      era.problems.push_back("There's no era \"" + name + "\" (" +
                             folder.AppendASCII("era.json").AsUTF8Unsafe() +
                             "). Using Chrome 47.");
      // It may be only a file that's missing: its era is still found next time.
      era.name = kDefaultEra;
      era.folders.push_back(eras.AppendASCII(kDefaultEra));
      era.folders.push_back(eras.AppendASCII("25"));
      break;
    }
    era.folders.push_back(folder);
    std::string based_on;
    if (json) {
      if (const base::Value* value = json->Find("based_on")) {
        based_on = value->is_int()      ? base::NumberToString(value->GetInt())
                   : value->is_string() ? value->GetString()
                                        : std::string();
      }
      files.emplace_back(folder, std::move(*json));
    }
    if (built_in) {
      era.built_in = *built_in;
      if (era.built_in == Era::kChrome47) {
        // Most of its pages and texts were still Chrome 25's.
        era.folders.push_back(eras.AppendASCII("25"));
      }
      break;
    }
    name = based_on.empty() ? "5" : based_on;
    if (files.size() > 20) {
      era.problems.push_back(
          "The eras are based on each other in a circle, at \"" + name +
          "\". Using Chrome 5.");
      break;
    }
  }

  era.all_eras = AllEras(eras);

  // Now the other way: each one changes what the one below it says.
  era.numbers = BuiltInNumbers(era.built_in);
  for (auto file = files.rbegin(); file != files.rend(); ++file) {
    for (const auto [key, value] : file->second) {
      // For chrome://eras.
      if (key == "based_on" || key == "title" || key == "about") {
        continue;
      }
      if (key == "brand" && value.is_dict()) {
        const std::string* const short_name =
            value.GetDict().FindString("name");
        const std::string* const long_name =
            value.GetDict().FindString("long_name");
        if (!short_name || short_name->empty()) {
          era.problems.push_back(
              file->first.AppendASCII("era.json").AsUTF8Unsafe() +
              ": brand needs a \"name\"");
          continue;
        }
        era.brand = Brand::kChromium;
        era.own_brand = OwnBrand{.long_name = base::UTF8ToUTF16(
                                     long_name ? *long_name : *short_name),
                                 .short_name = base::UTF8ToUTF16(*short_name),
                                 .folder = file->first.AppendASCII("brand")};
        continue;
      }
      if (key == "brand") {
        era.own_brand.reset();
        if (!value.is_string() || !ParseBrand(value.GetString(), era.brand)) {
          era.problems.push_back(
              file->first.AppendASCII("era.json").AsUTF8Unsafe() +
              ": brand has to be \"chrome\", \"chromium\" or "
              "{\"name\": \"...\"}");
        }
        continue;
      }
      const std::string wrong = SetNumber(era.numbers, key, value);
      if (!wrong.empty()) {
        era.problems.push_back(
            file->first.AppendASCII("era.json").AsUTF8Unsafe() + ": " + key +
            " " + wrong);
      }
    }
  }

  const std::string& brand = look.brand;
  if (!brand.empty() && !ParseBrand(brand, era.brand)) {
    era.problems.push_back("There's no brand \"" + brand +
                           "\", only chrome and chromium.");
  }
  if (!brand.empty()) {
    era.own_brand.reset();
  }
  // The pages below already need it. Those of other eras get ours.
  if (!is_for_pages) {
    SetBrand(era.brand, era.own_brand ? &*era.own_brand : nullptr);
  }

  // The developer tools. Without a folder for this version: Chrome 66's.
  const int devtools_version = era.numbers.devtools_version;
  if (look.devtools == "old" ||
      (look.devtools != "modern" && devtools_version)) {
    for (const int version : {devtools_version, 66}) {
      const base::FilePath folder =
          FilesFolder()
              .AppendASCII("devtools")
              .AppendASCII(base::NumberToString(version));
      if (base::PathExists(folder.AppendASCII("devtools_app.html"))) {
        era.devtools = folder;
        break;
      }
    }
  }

  LoadTranslations(FilesFolder(), era);
  if (!is_for_pages) {
    LoadMenus(era);
  }

  // Pages. What an era doesn't have comes from the one below, and in the end
  // from Chrome 5. A folder without an index.html means: Chromium's own page.
  std::vector<base::FilePath> page_folders = era.folders;
  page_folders.push_back(eras.AppendASCII("5"));
  for (const base::FilePath& folder : page_folders) {
    base::FileEnumerator pages(folder.AppendASCII("pages"), /*recursive=*/false,
                               base::FileEnumerator::DIRECTORIES);
    for (base::FilePath page = pages.Next(); !page.empty();
         page = pages.Next()) {
      era.pages.emplace(page.BaseName().AsUTF8Unsafe(), page);
    }
  }
  for (const char* error_page : kErrorPages) {
    const auto page = era.pages.find(error_page);
    if (page != era.pages.end()) {
      era.error_pages[error_page] = OneFilePage(page->second);
      era.page_versions[error_page] = FolderVersion(page->second);
      era.pages.erase(page);
    }
  }
  if (const auto player = era.pages.find(kPlayerPage);
      player != era.pages.end()) {
    era.player = OneFileStyle(player->second, "player.css");
    era.page_versions[kPlayerPage] = FolderVersion(player->second);
    era.pages.erase(player);
  }
  if (const auto controls = era.pages.find(kControlsPage);
      controls != era.pages.end()) {
    era.controls = OneFileStyle(controls->second, "controls.css");
    era.page_versions[kControlsPage] = FolderVersion(controls->second);
    era.pages.erase(controls);
  }
  std::erase_if(era.pages, [](const auto& page) {
    return !base::PathExists(page.second.AppendASCII("index.html"));
  });
  for (const auto& [host, folder] : era.pages) {
    // Its own files, and the ones it can use from shared/ next to pages/.
    era.page_versions[host] =
        FolderVersion(folder) +
        FolderVersion(folder.DirName().DirName().AppendASCII("shared"));
  }
  return loaded;
}

// Shows `page` as it is in `from`, or Chromium's own if that's null.
void UsePage(EraData& era,
             const std::string& page,
             const std::shared_ptr<EraData>& from) {
  const auto take = [&](auto member) {
    auto& ours = era.*member;
    ours.erase(page);
    if (from) {
      const auto& theirs = (*from).*member;
      if (const auto it = theirs.find(page); it != theirs.end()) {
        ours.insert(*it);
      }
    }
  };
  take(&EraData::pages);
  take(&EraData::error_pages);
  take(&EraData::page_versions);

  // Two eras can have the same files, with other texts.
  std::string& version = era.page_versions[page];
  version += from ? "from " + from->name : "modern";
  if (from) {
    era.page_eras[page] = from;
    std::string texts;
    for (const auto& [english, translation] : from->page_texts) {
      base::StrAppend(&texts, {english, "\n", translation, "\n"});
    }
    version += base::NumberToString(base::FastHash(texts));
  } else if (base::Contains(kErrorPages, page)) {
    era.error_pages[page].clear();
  }

  // In some eras, these aren't pages but windows.
  if (page == kClassicSettingsHost) {
    era.numbers.options_is_window = from && from->numbers.options_is_window;
  } else if (page == "help") {
    era.numbers.about_is_window = from && from->numbers.about_is_window;
  } else if (page == "print") {
    era.numbers.has_print_preview = !from || from->numbers.has_print_preview;
  }
}

// Look::pages.
void MixPages(const Look& look, EraData& era) {
  std::map<std::string, std::shared_ptr<EraData>> loaded;
  const auto load = [&](const std::string& name) {
    std::shared_ptr<EraData>& from = loaded[name];
    if (!from) {
      from = LoadOneEra({.era = name}, /*is_for_pages=*/true);
      era.problems.insert(era.problems.end(), from->problems.begin(),
                          from->problems.end());
    }
    return from;
  };

  // The page of the "Apps" button is made of Chrome 25's new tab page, and it
  // doesn't change with the one that you choose below.
  if (era.numbers.has_apps_button) {
    constexpr char kFile[] = "apps.html";
    const auto ntp = era.pages.find(kClassicNtpPage);
    if (ntp != era.pages.end() &&
        base::PathExists(ntp->second.AppendASCII(kFile))) {
      era.pages[kClassicAppsHost] = ntp->second;
      era.page_versions[kClassicAppsHost] = era.page_versions[kClassicNtpPage];
    } else if (const std::shared_ptr<EraData> from =
                   LoadOneEra({.era = "47"}, /*is_for_pages=*/true);
               from->pages.contains(kClassicNtpPage)) {
      // Pictures that this era has too are its own: the logo, the store.
      from->folders.insert(from->folders.begin(), era.folders.begin(),
                           era.folders.end());
      era.pages[kClassicAppsHost] = from->pages[kClassicNtpPage];
      era.page_versions[kClassicAppsHost] =
          from->page_versions[kClassicNtpPage];
      era.page_eras[kClassicAppsHost] = from;
    }
  }

  for (const std::string& choice :
       base::SplitString(look.pages, ", ", base::TRIM_WHITESPACE,
                         base::SPLIT_WANT_NONEMPTY)) {
    const size_t equals = choice.find('=');
    if (equals == std::string::npos || equals == 0 ||
        equals + 1 == choice.size()) {
      era.problems.push_back("Pages from other looks: \"" + choice +
                             "\" has to be like new-tab=47.");
      continue;
    }
    std::string page = choice.substr(0, equals);
    const std::string name = choice.substr(equals + 1);
    page = page == "new-tab"    ? kClassicNtpPage
           : page == "settings" ? kClassicSettingsHost
                                : page;
    if (name == era.name) {
      continue;
    }
    std::shared_ptr<EraData> from;
    if (name != "modern") {
      from = load(name);
    } else if (page == kClassicNtpPage || page == kIncognitoPage) {
      era.problems.push_back(
          "Pages from other looks: there's no modern new tab page.");
      continue;
    }
    if (page == "errors") {
      for (const char* error_page : kErrorPages) {
        UsePage(era, error_page, from);
      }
    } else {
      UsePage(era, page, from);
    }
  }
}

}  // namespace

std::unique_ptr<EraData> LoadEra() {
  const Look look = GetLook();
  std::unique_ptr<EraData> era = LoadOneEra(look, /*is_for_pages=*/false);
  MixPages(look, *era);
  for (const std::string& problem : era->problems) {
    LOG(ERROR) << "Classic: " << problem;
  }
  return era;
}

const EraData& EraForPage(const std::string& page) {
  const EraData& era = CurrentEra();
  const auto it = era.page_eras.find(page);
  return it == era.page_eras.end() ? era : *it->second;
}

void UseEra(std::unique_ptr<EraData> era) {
  // Keeps them all, see the header.
  static base::NoDestructor<std::vector<std::unique_ptr<EraData>>> all;
  // Negative: real pictures have positive numbers.
  static int next_key = -1;
  const EraData* const old = g_era;
  for (const auto& [id, png] : era->picture_files) {
    const auto it =
        old ? old->picture_files.find(id) : era->picture_files.end();
    const bool same =
        old && it != old->picture_files.end() && it->second == png;
    era->picture_file_keys[id] =
        same ? old->picture_file_keys.at(id) : next_key--;
  }
  g_era = era.get();
  all->push_back(std::move(era));
}

const EraData& CurrentEra() {
  if (!g_era) {
    // Someone asks before RegisterEraPictures(), like a test.
    UseEra(LoadEra());
  }
  return *g_era;
}

base::FilePath ErasFolder() {
  return FilesFolder().AppendASCII("eras");
}

base::FilePath TranslationsFolder() {
  return FilesFolder().AppendASCII("translations");
}

const EraData* CurrentEraIfAny() {
  return g_era;
}

WindowFrame GetWindowFrame() {
  // Other processes have no era.
  const EraData* const era = g_era;
  return era ? era->frame : ParseWindowFrame(GetLook().frame);
}

AvatarChoice GetAvatarChoice() {
  const EraData* const era = g_era;
  return era ? era->avatar : ParseAvatarChoice(GetLook().avatar);
}

bool HasOldMenus() {
  return (CurrentEra().menus == "native" || HasOldMenuItems()) &&
         !Numbers().menus_are_flat;
}

bool HasFlatMenus() {
  return (CurrentEra().menus == "native" || HasOldMenuItems()) &&
         Numbers().menus_are_flat;
}

bool HasOldMenuItems() {
  const EraData& era = CurrentEra();
  return era.menus == "old" ||
         (era.menus != "modern" && era.menus != "native" &&
          era.numbers.has_old_menus);
}

ZoomDisplay GetZoomDisplay() {
  const EraData& era = CurrentEra();
  if (era.zoom == "none") {
    return ZoomDisplay::kNothing;
  }
  const bool has_icon =
      era.zoom == "icon" || (era.zoom != "bubble" && era.numbers.has_zoom_icon);
  return has_icon ? ZoomDisplay::kIconAndBubble : ZoomDisplay::kBubble;
}

bool HasNativeTooltips() {
  const EraData& era = CurrentEra();
  return era.tooltips == "windows" ||
         (era.tooltips != "modern" && era.numbers.has_native_tooltips);
}

int GetNotificationStyle() {
  const EraData& era = CurrentEra();
  return era.notifications == "windows" ? 0 : era.numbers.notification_style;
}

int GetPdfToolbarStyle() {
  const EraData& era = CurrentEra();
  return era.pdf == "modern" ? 0 : era.numbers.pdf_toolbar_style;
}

bool HasTabPreview() {
  const EraData& era = CurrentEra();
  return era.tab_preview == "always" ||
         (era.tab_preview != "never" && era.numbers.has_tab_preview);
}

Era GetEra() {
  return CurrentEra().built_in;
}

const EraNumbers& Numbers() {
  return CurrentEra().numbers;
}

const std::string* ErrorPageFile(const std::string& name) {
  const auto& pages = CurrentEra().error_pages;
  const auto page = pages.find(name);
  return page == pages.end() ? nullptr : &page->second;
}

const std::string* PlayerFile() {
  const EraData& era = CurrentEra();
  return era.player ? &*era.player : nullptr;
}

const std::string* ControlsFile() {
  const EraData& era = CurrentEra();
  return era.controls ? &*era.controls : nullptr;
}

int PictureForEra(int resource_id) {
  // Other processes use pictures too, and have no era.
  const EraData* const era = g_era;
  // A file wins from a built-in picture.
  if (!era || era->picture_files.contains(resource_id)) {
    return resource_id;
  }
  const auto it = era->pictures.find(resource_id);
  return it == era->pictures.end() ? resource_id : it->second;
}

int PictureCacheKey(int resource_id) {
  const EraData* const era = g_era;
  if (!era) {
    return resource_id;
  }
  const auto it = era->picture_file_keys.find(resource_id);
  return it == era->picture_file_keys.end() ? resource_id : it->second;
}

const std::string* PictureFile(int resource_id) {
  const EraData* const era = g_era;
  if (!era) {
    return nullptr;
  }
  const auto it = era->picture_files.find(resource_id);
  return it == era->picture_files.end() ? nullptr : &it->second;
}

}  // namespace classic
