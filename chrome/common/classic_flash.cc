// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/common/classic_flash.h"

#include <optional>
#include <string>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/json/json_reader.h"
#include "base/no_destructor.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "base/version.h"
#include "build/build_config.h"
#include "content/public/common/content_switches.h"
#include "ppapi/buildflags/buildflags.h"

#if BUILDFLAG(IS_WIN)
#include "base/win/registry.h"
#endif

#if BUILDFLAG(ENABLE_PPAPI)
#include "ppapi/shared_impl/ppapi_permissions.h"
#endif

namespace classic {

namespace {

constexpr char kPathSwitch[] = "ppapi-flash-path";
constexpr char kVersionSwitch[] = "ppapi-flash-version";

struct Player {
  base::FilePath path;
  base::Version version;
};

#if BUILDFLAG(IS_WIN)
// Adobe's manifest.json next to it says what it is.
base::Version ReadVersion(const base::FilePath& player) {
  std::string json;
  if (!base::ReadFileToStringWithMaxSize(
          player.DirName().AppendASCII("manifest.json"), &json, 64 * 1024)) {
    return base::Version();
  }
  const std::optional<base::DictValue> manifest =
      base::JSONReader::ReadDict(json, base::JSON_ALLOW_TRAILING_COMMAS);
  if (!manifest) {
    return base::Version();
  }
  const std::string* name = manifest->FindString("name");
  const std::string* arch = manifest->FindString("x-ppapi-arch");
  const std::string* version = manifest->FindString("version");
#if defined(ARCH_CPU_ARM64)
  constexpr char kArch[] = "arm64";
#elif defined(ARCH_CPU_X86_64)
  constexpr char kArch[] = "x64";
#else
  constexpr char kArch[] = "ia32";
#endif
  if (!name || *name != "Flapper" || !arch || *arch != kArch || !version) {
    return base::Version();
  }
  return base::Version(*version);
}

// Asked once, while the browser starts and may still read files.
std::optional<Player> FindInstalled() {
  std::wstring path;
  if (base::win::RegKey(HKEY_LOCAL_MACHINE,
                        L"SOFTWARE\\Macromedia\\FlashPlayerPepper",
                        KEY_QUERY_VALUE)
          .ReadValue(L"PlayerPath", &path) != ERROR_SUCCESS) {
    return std::nullopt;
  }
  Player player{base::FilePath(path)};
  if (!player.path.IsAbsolute() || !base::PathExists(player.path)) {
    return std::nullopt;
  }
  player.version = ReadVersion(player.path);
  if (!player.version.IsValid()) {
    return std::nullopt;
  }
  return player;
}
#endif  // BUILDFLAG(IS_WIN)

std::optional<Player> Find() {
  const auto& command_line = *base::CommandLine::ForCurrentProcess();
  if (command_line.HasSwitch(kPathSwitch)) {
    Player player{
        command_line.GetSwitchValuePath(kPathSwitch),
        base::Version(command_line.GetSwitchValueASCII(kVersionSwitch))};
    if (!player.version.IsValid()) {
      player.version = base::Version("11.2.999.999");
    }
    return player;
  }
#if BUILDFLAG(IS_WIN)
  if (!command_line.HasSwitch(switches::kProcessType)) {
    return FindInstalled();
  }
#endif
  return std::nullopt;
}

const std::optional<Player>& GetPlayer() {
  static const base::NoDestructor<std::optional<Player>> player(Find());
  return *player;
}

}  // namespace

void AddFlash(std::vector<content::WebPluginInfo>* plugins) {
#if BUILDFLAG(ENABLE_PPAPI)
  const std::optional<Player>& player = GetPlayer();
  if (!player) {
    return;
  }
  content::WebPluginInfo info;
  // Pages look for exactly this: "Shockwave Flash 34.0 r0".
  info.name = u"Shockwave Flash";
  std::vector<uint32_t> version = player->version.components();
  version.resize(4);
  info.desc = base::StrCat({info.name, u" ", base::NumberToString16(version[0]),
                            u".", base::NumberToString16(version[1]), u" r",
                            base::NumberToString16(version[2])});
  info.version = base::ASCIIToUTF16(player->version.GetString());
  info.path = player->path;
  info.type = content::WebPluginInfo::PLUGIN_TYPE_PEPPER_OUT_OF_PROCESS;
  info.pepper_permissions = ppapi::PERMISSION_DEFAULT | ppapi::PERMISSION_DEV |
                            ppapi::PERMISSION_PRIVATE |
                            ppapi::PERMISSION_BYPASS_USER_GESTURE |
                            ppapi::PERMISSION_FLASH;
  info.mime_types.emplace_back("application/x-shockwave-flash", "swf",
                               "Shockwave Flash");
  info.mime_types.emplace_back("application/futuresplash", "spl",
                               "FutureSplash Player");
  plugins->push_back(std::move(info));
#endif  // BUILDFLAG(ENABLE_PPAPI)
}

void AppendFlashSwitches(base::CommandLine* command_line) {
  if (const std::optional<Player>& player = GetPlayer()) {
    command_line->AppendSwitchPath(kPathSwitch, player->path);
    command_line->AppendSwitchASCII(kVersionSwitch,
                                    player->version.GetString());
  }
}

bool IsFlash(const content::WebPluginInfo& plugin) {
  const std::optional<Player>& player = GetPlayer();
  return player && plugin.path == player->path;
}

}  // namespace classic
