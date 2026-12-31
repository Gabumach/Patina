// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/installer/setup/classic_era_choice.h"

#include <initializer_list>
#include <optional>
#include <utility>

#include "base/base_paths.h"
#include "base/command_line.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/files/important_file_writer.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/logging.h"
#include "base/no_destructor.h"
#include "base/path_service.h"
#include "base/values.h"
#include "chrome/common/chrome_constants.h"

namespace installer {

namespace {

// See components/webui/flags/flags_ui_pref_names.cc.
constexpr char kFlags[] = "browser.enabled_labs_experiments";
constexpr char kFlagTexts[] = "browser.enabled_labs_experiments_origin_lists";
constexpr char kNoDesktopShortcut[] = "no-desktop-shortcut";
constexpr char kNoStartMenuShortcut[] = "no-start-menu-shortcut";
constexpr char kShortcutName[] = "shortcut-name";
constexpr char kEraFlag[] = "classic-era";
// See kClassicBrandChoices in chrome/browser/about_flags.cc.
constexpr char kBrandFlagChromium[] = "classic-brand@1";
constexpr char kBrandFlagChrome[] = "classic-brand@2";

// Nothing if there's a file that can't be read: it isn't written then either.
std::optional<base::DictValue> ReadLocalState(const base::FilePath& file) {
  if (!base::PathExists(file)) {
    return base::DictValue();
  }
  std::string text;
  if (!base::ReadFileToString(file, &text)) {
    return std::nullopt;
  }
  return base::JSONReader::ReadDict(text, base::JSON_PARSE_RFC);
}

}  // namespace

ClassicShortcuts& GetClassicShortcuts() {
  static base::NoDestructor<ClassicShortcuts> shortcuts([] {
    const base::CommandLine& command_line =
        *base::CommandLine::ForCurrentProcess();
    return ClassicShortcuts{
        .on_desktop = !command_line.HasSwitch(kNoDesktopShortcut),
        .in_start_menu = !command_line.HasSwitch(kNoStartMenuShortcut),
        .name = command_line.GetSwitchValueNative(kShortcutName)};
  }());
  return *shortcuts;
}

void AppendClassicShortcutSwitches(base::CommandLine& command_line) {
  const ClassicShortcuts& shortcuts = GetClassicShortcuts();
  if (!shortcuts.on_desktop) {
    command_line.AppendSwitch(kNoDesktopShortcut);
  }
  if (!shortcuts.in_start_menu) {
    command_line.AppendSwitch(kNoStartMenuShortcut);
  }
  if (!shortcuts.name.empty()) {
    command_line.AppendSwitchNative(kShortcutName, shortcuts.name);
  }
}

std::wstring GetShortcutName(const std::string& brand) {
  const std::wstring name = brand == "chrome"     ? L"Google Chrome"
                            : brand == "chromium" ? L"Chromium"
                                                  : L"";
  if (!name.empty()) {
    for (const int folder : std::initializer_list<int>{base::DIR_USER_DESKTOP,
                                                       base::DIR_START_MENU}) {
      base::FilePath path;
      if (!base::PathService::Get(folder, &path) ||
          base::PathExists(path.Append(name + L".lnk"))) {
        return std::wstring();
      }
    }
  }
  return name;
}

std::string ReadClassicEra(const base::FilePath& user_data_dir) {
  const std::optional<base::DictValue> state =
      ReadLocalState(user_data_dir.Append(chrome::kLocalStateFilename));
  if (state) {
    const base::ListValue* flags = state->FindListByDottedPath(kFlags);
    const base::DictValue* texts = state->FindDictByDottedPath(kFlagTexts);
    const std::string* era = texts ? texts->FindString(kEraFlag) : nullptr;
    if (flags && flags->contains(kEraFlag) && era && !era->empty()) {
      return *era;
    }
  }
  return kDefaultClassicEra;
}

std::string ReadClassicBrand(const base::FilePath& user_data_dir) {
  const std::optional<base::DictValue> state =
      ReadLocalState(user_data_dir.Append(chrome::kLocalStateFilename));
  const base::ListValue* const flags =
      state ? state->FindListByDottedPath(kFlags) : nullptr;
  if (flags && flags->contains(kBrandFlagChromium)) {
    return "chromium";
  }
  return flags && flags->contains(kBrandFlagChrome) ? "chrome" : "";
}

bool SaveClassicLook(const base::FilePath& user_data_dir,
                     const std::string& era,
                     const std::string& brand) {
  const base::FilePath file = user_data_dir.Append(chrome::kLocalStateFilename);
  std::optional<base::DictValue> state = ReadLocalState(file);
  if (!state) {
    LOG(ERROR) << "Can't read " << file << ", so the look isn't saved.";
    return false;
  }
  base::ListValue flags;
  if (const base::ListValue* old = state->FindListByDottedPath(kFlags)) {
    flags = old->Clone();
  }
  base::DictValue texts;
  if (const base::DictValue* old = state->FindDictByDottedPath(kFlagTexts)) {
    texts = old->Clone();
  }
  flags.EraseValue(base::Value(kEraFlag));
  texts.Remove(kEraFlag);
  if (era != kDefaultClassicEra) {
    flags.Append(kEraFlag);
    texts.Set(kEraFlag, era);
  }
  flags.EraseValue(base::Value(kBrandFlagChromium));
  flags.EraseValue(base::Value(kBrandFlagChrome));
  if (brand == "chromium") {
    flags.Append(kBrandFlagChromium);
  } else if (brand == "chrome") {
    flags.Append(kBrandFlagChrome);
  }
  state->SetByDottedPath(kFlags, std::move(flags));
  state->SetByDottedPath(kFlagTexts, std::move(texts));
  const std::optional<std::string> text = base::WriteJson(*state);
  return text && base::CreateDirectory(user_data_dir) &&
         base::ImportantFileWriter::WriteFileAtomically(file, *text);
}

}  // namespace installer
