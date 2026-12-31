// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/win/classic_shortcuts.h"

#include <windows.h>

#include <shlobj.h>

#include <algorithm>
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "base/base_paths.h"
#include "base/command_line.h"
#include "base/files/file_enumerator.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/logging.h"
#include "base/no_destructor.h"
#include "base/path_service.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions_win.h"
#include "base/task/single_thread_task_runner.h"
#include "base/task/thread_pool.h"
#include "base/time/time.h"
#include "base/win/shortcut.h"
#include "chrome/browser/win/app_icon.h"
#include "chrome/common/chrome_paths.h"
#include "chrome/common/chrome_paths_internal.h"
#include "chrome/common/chrome_switches.h"
#include "ui/classic/look.h"
#include "ui/gfx/image/image_family.h"
#include "ui/gfx/win/icon_util.h"

namespace {

constexpr auto kNames = std::to_array<std::wstring_view>(
    {L"Patina", L"Chromium", L"Google Chrome"});

std::wstring_view GetName() {
  const std::string brand = classic::GetLook().brand;
  return brand == "chrome"     ? kNames[2]
         : brand == "chromium" ? kNames[1]
                               : kNames[0];
}

// Whether we, or the installer, gave it this name.
bool IsOurName(std::wstring_view name) {
  return std::ranges::contains(kNames, name);
}

// Nothing if `file` opens something else, or one certain user or app: the names
// and icons of those come from ProfileShortcutManager.
std::optional<base::win::ShortcutProperties> ReadOurShortcut(
    const base::FilePath& file,
    const base::FilePath& exe) {
  using Properties = base::win::ShortcutProperties;
  Properties properties;
  if (!base::win::ResolveShortcutProperties(
          file,
          Properties::PROPERTIES_TARGET | Properties::PROPERTIES_ARGUMENTS |
              Properties::PROPERTIES_ICON,
          &properties) ||
      !base::FilePath::CompareEqualIgnoreCase(properties.target.value(),
                                              exe.value())) {
    return std::nullopt;
  }
  const base::CommandLine command_line = base::CommandLine::FromString(
      base::StrCat({L"\"", exe.value(), L"\" ", properties.arguments}));
  if (command_line.HasSwitch(switches::kProfileDirectory) ||
      command_line.HasSwitch(switches::kApp) ||
      command_line.HasSwitch(switches::kAppId)) {
    return std::nullopt;
  }
  return properties;
}

void SetIcon(const base::FilePath& file,
             const base::win::ShortcutProperties& old,
             const base::FilePath& exe,
             const base::FilePath& icon) {
  const bool is_ours =
      old.icon.empty() ||
      base::FilePath::CompareEqualIgnoreCase(old.icon.value(), exe.value()) ||
      icon.DirName().IsParent(old.icon);
  if (!is_ours || old.icon == icon) {
    return;
  }
  base::win::ShortcutProperties properties;
  properties.set_icon(icon, 0);
  if (!base::win::CreateOrUpdateShortcutLink(
          file, properties, base::win::ShortcutOperation::kUpdateExisting)) {
    LOG(ERROR) << "Can't change the icon of " << file;
    return;
  }
  ::SHChangeNotify(SHCNE_UPDATEITEM, SHCNF_PATH, file.value().c_str(), nullptr);
}

void SetName(const base::FilePath& file,
             const base::FilePath& new_file,
             const base::FilePath& exe) {
  if (file == new_file ||
      !IsOurName(file.BaseName().RemoveExtension().value())) {
    return;
  }
  if (base::PathExists(new_file)) {
    // Installing again puts "Patina" next to the one with the new name.
    // Another program's stays, and ours keeps its name then.
    if (ReadOurShortcut(new_file, exe) && base::DeleteFile(file)) {
      ::SHChangeNotify(SHCNE_DELETE, SHCNF_PATH, file.value().c_str(), nullptr);
    }
    return;
  }
  if (!base::Move(file, new_file)) {
    LOG(ERROR) << "Can't rename " << file;
    return;
  }
  // So it keeps its place on the desktop.
  ::SHChangeNotify(SHCNE_RENAMEITEM, SHCNF_PATH, file.value().c_str(),
                   new_file.value().c_str());
}

void UpdateFolder(int folder,
                  bool with_names,
                  std::wstring_view name,
                  const base::FilePath& exe,
                  const base::FilePath& icon) {
  base::FilePath path;
  if (!base::PathService::Get(folder, &path)) {
    return;
  }
  const base::FilePath new_file = path.Append(base::StrCat({name, L".lnk"}));

  std::vector<base::FilePath> files;
  base::FileEnumerator(path, /*recursive=*/false, base::FileEnumerator::FILES,
                       L"*.lnk")
      .ForEach([&](const base::FilePath& file) { files.push_back(file); });
  for (const base::FilePath& file : files) {
    if (const auto shortcut = ReadOurShortcut(file, exe)) {
      SetIcon(file, *shortcut, exe, icon);
      if (with_names) {
        SetName(file, new_file, exe);
      }
    }
  }
}

void UpdateNow(const base::FilePath& exe, const base::FilePath& user_data_dir) {
  const base::FilePath icon = GetClassicIconFile(user_data_dir);
  if (icon.empty()) {
    return;
  }
  const std::wstring_view name = GetName();
  UpdateFolder(base::DIR_USER_DESKTOP, /*with_names=*/true, name, exe, icon);
  UpdateFolder(base::DIR_START_MENU, /*with_names=*/true, name, exe, icon);
  // Windows wouldn't find a pinned one with another name.
  UpdateFolder(base::DIR_TASKBAR_PINS, /*with_names=*/false, name, exe, icon);
}

}  // namespace

base::FilePath GetClassicIconFile(const base::FilePath& user_data_dir) {
  // One file for each logo, because Windows remembers what's in it. They stay:
  // somebody may have put a shortcut somewhere else.
  const base::FilePath icon =
      user_data_dir.Append(L"Shortcut icons")
          .Append(base::StrCat(
              {base::NumberToWString(GetAppIconVersion()), L".ico"}));
  if (!base::PathExists(icon)) {
    const std::unique_ptr<gfx::ImageFamily> family = GetAppIconImageFamily();
    if (!family || !base::CreateDirectory(icon.DirName()) ||
        !IconUtil::CreateIconFileFromImageFamily(*family, icon)) {
      LOG(ERROR) << "Can't write " << icon;
      return base::FilePath();
    }
  }
  return icon;
}

void UpdateClassicShortcuts() {
  base::FilePath exe;
  base::FilePath user_data_dir;
  base::FilePath default_dir;
  // One with a folder of its own isn't what the shortcuts open.
  if (!base::PathService::Get(base::FILE_EXE, &exe) ||
      !base::PathService::Get(chrome::DIR_USER_DATA, &user_data_dir) ||
      !chrome::GetDefaultUserDataDirectory(&default_dir) ||
      user_data_dir != default_dir) {
    return;
  }
  // One after the other, so the last choice wins.
  static const base::NoDestructor<scoped_refptr<base::SingleThreadTaskRunner>>
      runner(base::ThreadPool::CreateCOMSTATaskRunner(
          {base::MayBlock(), base::TaskPriority::BEST_EFFORT}));
  // The new look is loaded by then.
  (*runner)->PostDelayedTask(FROM_HERE,
                             base::BindOnce(&UpdateNow, exe, user_data_dir),
                             base::Seconds(2));
}
