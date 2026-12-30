// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/installer/setup/classic_files.h"

#include <set>
#include <string>
#include <vector>

#include "base/files/file_enumerator.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/logging.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_split.h"

namespace installer {

namespace {

constexpr wchar_t kFolder[] = L"classic";
constexpr wchar_t kErasFolder[] = L"eras";
constexpr wchar_t kListFile[] = L"installed.txt";

base::FilePath ClassicFolder(const base::FilePath& target_path) {
  return target_path.DirName().Append(kFolder);
}

std::vector<base::FilePath> NamesIn(const base::FilePath& folder) {
  std::vector<base::FilePath> names;
  base::FileEnumerator entries(
      folder, /*recursive=*/false,
      base::FileEnumerator::FILES | base::FileEnumerator::DIRECTORIES);
  for (base::FilePath path = entries.Next(); !path.empty();
       path = entries.Next()) {
    names.push_back(path.BaseName());
  }
  return names;
}

// What's replaced as a whole, relative to the folder: each look, and everything
// else at the top.
std::vector<base::FilePath> PartsOf(const base::FilePath& folder) {
  std::vector<base::FilePath> parts;
  for (const base::FilePath& name : NamesIn(folder)) {
    if (name.value() != kErasFolder) {
      parts.push_back(name);
      continue;
    }
    for (const base::FilePath& era : NamesIn(folder.Append(name))) {
      parts.push_back(name.Append(era));
    }
  }
  return parts;
}

// The parts that an earlier setup.exe installed.
std::set<base::FilePath> ReadList(const base::FilePath& folder) {
  std::set<base::FilePath> parts;
  std::string text;
  if (!base::ReadFileToString(folder.Append(kListFile), &text)) {
    return parts;
  }
  for (const std::string& line :
       base::SplitString(text, "\r\n", base::TRIM_WHITESPACE,
                         base::SPLIT_WANT_NONEMPTY)) {
    const base::FilePath part = base::FilePath::FromUTF8Unsafe(line);
    // Someone may have edited it, and what's in it gets deleted.
    const std::vector<std::wstring> names = part.GetComponents();
    const bool is_a_look = names.size() == 2 && names.front() == kErasFolder;
    const bool is_at_the_top = names.size() == 1 && part.value() != kErasFolder;
    if (!part.IsAbsolute() && !part.ReferencesParent() &&
        part.BaseName().value() != base::FilePath::kCurrentDirectory &&
        (is_a_look || is_at_the_top)) {
      parts.insert(part);
    }
  }
  return parts;
}

// Someone's own look that has the name of one of ours.
bool MoveAside(const base::FilePath& path) {
  for (int i = 1; i < 100; ++i) {
    const base::FilePath to = path.InsertBeforeExtensionASCII(
        i == 1 ? "-mine" : base::StrCat({"-mine-", base::NumberToString(i)}));
    if (!base::PathExists(to)) {
      return base::Move(path, to);
    }
  }
  return false;
}

}  // namespace

bool InstallClassicFiles(const base::FilePath& unpacked_dir,
                         const base::FilePath& target_path) {
  const base::FilePath from = unpacked_dir.Append(kFolder);
  const base::FilePath to = ClassicFolder(target_path);
  const std::vector<base::FilePath> parts = PartsOf(from);
  if (parts.empty() || !base::CreateDirectory(to.Append(kErasFolder))) {
    LOG(ERROR) << "No looks to install, or no folder for them: " << to;
    return false;
  }

  const std::set<base::FilePath> old_parts = ReadList(to);
  // First the list: if something fails halfway, the next setup.exe still knows
  // which ones are ours. It has the old ones too until they're gone.
  std::set<base::FilePath> all_parts = old_parts;
  bool ok = true;
  for (const base::FilePath& part : parts) {
    const base::FilePath path = to.Append(part);
    if (!old_parts.contains(part) && base::PathExists(path) &&
        !MoveAside(path)) {
      PLOG(ERROR) << "Can't rename " << path;
      return false;
    }
    all_parts.insert(part);
  }
  const auto write_list = [&to](const auto& list) {
    std::string text;
    for (const base::FilePath& part : list) {
      base::StrAppend(&text, {part.AsUTF8Unsafe(), "\r\n"});
    }
    return base::WriteFile(to.Append(kListFile), text);
  };
  if (!write_list(all_parts)) {
    PLOG(ERROR) << "Can't write in " << to;
    return false;
  }

  for (const base::FilePath& part : all_parts) {
    const base::FilePath path = to.Append(part);
    if (!base::DeletePathRecursively(path)) {
      PLOG(ERROR) << "Can't delete " << path;
      ok = false;
    }
  }
  for (const base::FilePath& part : parts) {
    if (!base::Move(from.Append(part), to.Append(part))) {
      PLOG(ERROR) << "Can't install " << to.Append(part);
      ok = false;
    }
  }
  return ok && write_list(parts);
}

void DeleteClassicFiles(const base::FilePath& target_path) {
  if (target_path.empty()) {
    return;
  }
  const base::FilePath folder = ClassicFolder(target_path);
  for (const base::FilePath& part : ReadList(folder)) {
    if (!base::DeletePathRecursively(folder.Append(part))) {
      PLOG(ERROR) << "Can't delete " << folder.Append(part);
    }
  }
  base::DeleteFile(folder.Append(kListFile));
  for (const base::FilePath& path : {folder.Append(kErasFolder), folder}) {
    if (base::IsDirectoryEmpty(path)) {
      base::DeleteFile(path);
    }
  }
}

}  // namespace installer
