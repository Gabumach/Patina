// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/flags/look_flags.h"

#include <set>
#include <string>

#include "chrome/browser/win/classic_shortcuts.h"
#include "components/webui/flags/flags_storage.h"
#include "content/public/browser/plugin_service.h"
#include "ui/classic/look.h"

namespace classic {

namespace {

constexpr char kEra[] = "classic-era";
constexpr char kBrand[] = "classic-brand";
constexpr char kFrame[] = "window-frame";
constexpr char kAvatar[] = "classic-avatar";
constexpr char kMenus[] = "classic-menus";
constexpr char kZoom[] = "classic-zoom";
constexpr char kDevTools[] = "classic-devtools";
constexpr char kFlash[] = "classic-flash";
constexpr char kControls[] = "classic-controls";
constexpr char kPages[] = "classic-pages";
constexpr char kTooltips[] = "classic-tooltips";
constexpr char kTabPreview[] = "classic-tab-preview";
constexpr char kNotifications[] = "classic-notifications";
constexpr char kPdf[] = "classic-pdf";

}  // namespace

bool SetLookFlag(flags_ui::FlagsStorage& storage,
                 std::string_view name,
                 bool enable) {
  // "window-frame@2": the third choice.
  const std::string_view entry = name.substr(0, name.find('@'));
  if (entry != kEra && entry != kBrand && entry != kFrame && entry != kAvatar &&
      entry != kMenus && entry != kZoom && entry != kDevTools &&
      entry != kFlash && entry != kControls && entry != kPages &&
      entry != kTooltips && entry != kTabPreview && entry != kNotifications &&
      entry != kPdf) {
    return false;
  }
  std::set<std::string> flags = storage.GetFlags();
  std::erase_if(flags, [entry](const std::string& flag) {
    return std::string_view(flag).substr(0, flag.find('@')) == entry;
  });
  // The first choice is the default, and isn't saved.
  if (enable && !name.ends_with("@0")) {
    flags.insert(std::string(name));
  }
  storage.SetFlags(flags);
  return true;
}

void ShowLookFlags(const flags_ui::FlagsStorage& storage) {
  // The choices as in about_flags.cc.
  const std::set<std::string> flags = storage.GetFlags();
  const auto has = [&flags](const char* entry, const char* choice) {
    return flags.contains(std::string(entry) + choice);
  };
  Look look;
  if (flags.contains(kEra)) {
    look.era = storage.GetStringFlag(kEra);
  }
  if (flags.contains(kPages)) {
    look.pages = storage.GetStringFlag(kPages);
  }
  look.brand = has(kBrand, "@1")   ? "chromium"
               : has(kBrand, "@2") ? "chrome"
                                   : "";
  look.frame = has(kFrame, "@1")   ? "windows"
               : has(kFrame, "@2") ? "blue"
               : has(kFrame, "@3") ? "flat"
                                   : "";
  look.avatar = has(kAvatar, "@1")   ? "always"
                : has(kAvatar, "@2") ? "never"
                                     : "";
  look.menus = has(kMenus, "@1")   ? "old"
               : has(kMenus, "@2") ? "native"
               : has(kMenus, "@3") ? "modern"
                                   : "";
  look.zoom = has(kZoom, "@1")   ? "icon"
              : has(kZoom, "@2") ? "bubble"
              : has(kZoom, "@3") ? "none"
                                 : "";
  look.devtools = has(kDevTools, "@1")   ? "old"
                  : has(kDevTools, "@2") ? "modern"
                                         : "";
  look.flash = has(kFlash, "@1") ? "ask" : has(kFlash, "@2") ? "always" : "";
  look.controls = has(kControls, "@1")   ? "windows"
                  : has(kControls, "@2") ? "chrome"
                  : has(kControls, "@3") ? "modern"
                                         : "";
  look.tooltips = has(kTooltips, "@1")   ? "windows"
                  : has(kTooltips, "@2") ? "modern"
                                         : "";
  look.tab_preview = has(kTabPreview, "@1")   ? "always"
                     : has(kTabPreview, "@2") ? "never"
                                              : "";
  look.notifications = has(kNotifications, "@1") ? "windows" : "";
  look.pdf = has(kPdf, "@1") ? "modern" : "";

  const FlashChoice old_flash = GetFlashChoice();
  SetLookFlags(look);
  UpdateClassicShortcuts();
  if (GetFlashChoice() != old_flash) {
    // What pages see in navigator.plugins, and new puzzle pieces.
    content::PluginService::GetInstance()->PurgePluginListCache(nullptr);
  }
}

}  // namespace classic
