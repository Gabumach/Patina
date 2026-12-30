// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/installer/setup/classic_era_choice.h"

#include <optional>
#include <utility>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/files/important_file_writer.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/logging.h"
#include "base/values.h"
#include "chrome/common/chrome_constants.h"

namespace installer {

namespace {

// See components/webui/flags/flags_ui_pref_names.cc.
constexpr char kFlags[] = "browser.enabled_labs_experiments";
constexpr char kFlagTexts[] = "browser.enabled_labs_experiments_origin_lists";
constexpr char kEraFlag[] = "classic-era";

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

bool SaveClassicEra(const base::FilePath& user_data_dir,
                    const std::string& era) {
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
  state->SetByDottedPath(kFlags, std::move(flags));
  state->SetByDottedPath(kFlagTexts, std::move(texts));
  const std::optional<std::string> text = base::WriteJson(*state);
  return text && base::CreateDirectory(user_data_dir) &&
         base::ImportantFileWriter::WriteFileAtomically(file, *text);
}

}  // namespace installer
