// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/classic/look.h"

#include <string>
#include <utility>

#include "base/files/file_path.h"
#include "base/functional/callback.h"
#include "base/no_destructor.h"
#include "base/strings/string_util.h"
#include "base/synchronization/lock.h"
#include "base/thread_annotations.h"
#include "ui/classic/brand.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"

namespace classic {

namespace {

constexpr char kWindowsFrameSwitch[] = "disable-windows10-custom-titlebar";
constexpr char kMicaSwitch[] = "windows11-mica-titlebar";
constexpr char kEnableFeaturesSwitch[] = "enable-features";
constexpr char kBlueFrameFeature[] = "ForceXpTheme";

struct State {
  State() {
    if (!base::CommandLine::InitializedForCurrentProcess()) {
      return;
    }
    const auto& command_line = *base::CommandLine::ForCurrentProcess();
    flags.era = command_line.GetSwitchValueASCII(kEraFlagSwitch);
    flags.brand = command_line.GetSwitchValueASCII(kBrandFlagSwitch);
    flags.frame = command_line.GetSwitchValueASCII(kFrameFlagSwitch);
    flags.avatar = command_line.GetSwitchValueASCII(kAvatarFlagSwitch);
    flags.menus = command_line.GetSwitchValueASCII(kMenusFlagSwitch);
    flags.zoom = command_line.GetSwitchValueASCII(kZoomFlagSwitch);
    flags.devtools = command_line.GetSwitchValueASCII(kDevToolsFlagSwitch);
    flags.flash = command_line.GetSwitchValueASCII(kFlashFlagSwitch);
    flags.controls = command_line.GetSwitchValueASCII(kControlsFlagSwitch);
    flags.pages = command_line.GetSwitchValueASCII(kPagesFlagSwitch);
    flags.tooltips = command_line.GetSwitchValueASCII(kTooltipsFlagSwitch);
    flags.tab_preview = command_line.GetSwitchValueASCII(kTabPreviewFlagSwitch);
    flags.notifications =
        command_line.GetSwitchValueASCII(kNotificationsFlagSwitch);
    flags.pdf = command_line.GetSwitchValueASCII(kPdfFlagSwitch);

    look = flags;
    if (command_line.HasSwitch(kEraSwitch)) {
      look.era = command_line.GetSwitchValueASCII(kEraSwitch);
    }
    if (command_line.HasSwitch(kBrandSwitch)) {
      look.brand = command_line.GetSwitchValueASCII(kBrandSwitch);
    }
    if (command_line.HasSwitch(kAvatarSwitch)) {
      look.avatar = command_line.GetSwitchValueASCII(kAvatarSwitch);
    }
    if (command_line.HasSwitch(kMenusSwitch)) {
      look.menus = command_line.GetSwitchValueASCII(kMenusSwitch);
    }
    if (command_line.HasSwitch(kZoomSwitch)) {
      look.zoom = command_line.GetSwitchValueASCII(kZoomSwitch);
    }
    if (command_line.HasSwitch(kDevToolsSwitch)) {
      look.devtools = command_line.GetSwitchValueASCII(kDevToolsSwitch);
    }
    if (command_line.HasSwitch(kFlashSwitch)) {
      look.flash = command_line.GetSwitchValueASCII(kFlashSwitch);
    }
    if (command_line.HasSwitch(kControlsSwitch)) {
      look.controls = command_line.GetSwitchValueASCII(kControlsSwitch);
    }
    if (command_line.HasSwitch(kPagesSwitch)) {
      look.pages = command_line.GetSwitchValueASCII(kPagesSwitch);
    }
    if (command_line.HasSwitch(kTooltipsSwitch)) {
      look.tooltips = command_line.GetSwitchValueASCII(kTooltipsSwitch);
    }
    if (command_line.HasSwitch(kTabPreviewSwitch)) {
      look.tab_preview = command_line.GetSwitchValueASCII(kTabPreviewSwitch);
    }
    if (command_line.HasSwitch(kNotificationsSwitch)) {
      look.notifications =
          command_line.GetSwitchValueASCII(kNotificationsSwitch);
    }
    if (command_line.HasSwitch(kPdfSwitch)) {
      look.pdf = command_line.GetSwitchValueASCII(kPdfSwitch);
    }
    if (command_line.HasSwitch(kWindowsFrameSwitch) ||
        command_line.HasSwitch(kMicaSwitch)) {
      look.frame = "windows";
    }
    // This one wins from Windows' own, like it always did.
    if (command_line.GetSwitchValueASCII(kEnableFeaturesSwitch)
            .find(kBlueFrameFeature) != std::string::npos) {
      look.frame = "blue";
    }
  }

  base::Lock lock;
  // What the flags say, and what counts.
  Look flags GUARDED_BY(lock);
  Look look GUARDED_BY(lock);
  bool era_changed GUARDED_BY(lock) = false;
  bool brand_changed GUARDED_BY(lock) = false;
  bool frame_changed GUARDED_BY(lock) = false;
  bool avatar_changed GUARDED_BY(lock) = false;
  bool menus_changed GUARDED_BY(lock) = false;
  bool zoom_changed GUARDED_BY(lock) = false;
  bool devtools_changed GUARDED_BY(lock) = false;
  bool flash_changed GUARDED_BY(lock) = false;
  bool controls_changed GUARDED_BY(lock) = false;
  bool pages_changed GUARDED_BY(lock) = false;
  bool tooltips_changed GUARDED_BY(lock) = false;
  bool tab_preview_changed GUARDED_BY(lock) = false;
  bool notifications_changed GUARDED_BY(lock) = false;
  bool pdf_changed GUARDED_BY(lock) = false;
  // Only on the UI thread.
  base::RepeatingClosure callback;
};

State& GetState() {
  static base::NoDestructor<State> state;
  return *state;
}

}  // namespace

Look GetLook() {
  State& state = GetState();
  base::AutoLock auto_lock(state.lock);
  return state.look;
}

void SetLookFlags(const Look& flags) {
  State& state = GetState();
  bool changed = false;
  {
    base::AutoLock auto_lock(state.lock);
    const auto update = [&changed](const std::string& to, std::string& flag,
                                   std::string& look, bool& this_changed) {
      if (to != flag) {
        flag = look = to;
        this_changed = changed = true;
      }
    };
    update(flags.era, state.flags.era, state.look.era, state.era_changed);
    update(flags.brand, state.flags.brand, state.look.brand,
           state.brand_changed);
    update(flags.frame, state.flags.frame, state.look.frame,
           state.frame_changed);
    update(flags.avatar, state.flags.avatar, state.look.avatar,
           state.avatar_changed);
    update(flags.menus, state.flags.menus, state.look.menus,
           state.menus_changed);
    update(flags.zoom, state.flags.zoom, state.look.zoom, state.zoom_changed);
    update(flags.devtools, state.flags.devtools, state.look.devtools,
           state.devtools_changed);
    update(flags.flash, state.flags.flash, state.look.flash,
           state.flash_changed);
    update(flags.controls, state.flags.controls, state.look.controls,
           state.controls_changed);
    update(flags.pages, state.flags.pages, state.look.pages,
           state.pages_changed);
    update(flags.tooltips, state.flags.tooltips, state.look.tooltips,
           state.tooltips_changed);
    update(flags.tab_preview, state.flags.tab_preview, state.look.tab_preview,
           state.tab_preview_changed);
    update(flags.notifications, state.flags.notifications,
           state.look.notifications, state.notifications_changed);
    update(flags.pdf, state.flags.pdf, state.look.pdf, state.pdf_changed);
  }
  if (changed && state.callback) {
    state.callback.Run();
  }
}

void SetLookChangedCallback(base::RepeatingClosure callback) {
  GetState().callback = std::move(callback);
}

void RemoveOldLookSwitches(base::CommandLine::SwitchMap& switches) {
  State& state = GetState();
  base::AutoLock auto_lock(state.lock);
  if (state.era_changed) {
    switches.erase(kEraSwitch);
  }
  if (state.brand_changed) {
    switches.erase(kBrandSwitch);
  }
  if (state.avatar_changed) {
    switches.erase(kAvatarSwitch);
  }
  if (state.menus_changed) {
    switches.erase(kMenusSwitch);
  }
  if (state.zoom_changed) {
    switches.erase(kZoomSwitch);
  }
  if (state.devtools_changed) {
    switches.erase(kDevToolsSwitch);
  }
  if (state.flash_changed) {
    switches.erase(kFlashSwitch);
  }
  if (state.controls_changed) {
    switches.erase(kControlsSwitch);
  }
  if (state.pages_changed) {
    switches.erase(kPagesSwitch);
  }
  if (state.tooltips_changed) {
    switches.erase(kTooltipsSwitch);
  }
  if (state.tab_preview_changed) {
    switches.erase(kTabPreviewSwitch);
  }
  if (state.notifications_changed) {
    switches.erase(kNotificationsSwitch);
  }
  if (state.pdf_changed) {
    switches.erase(kPdfSwitch);
  }
  if (state.frame_changed) {
    switches.erase(kWindowsFrameSwitch);
    switches.erase(kMicaSwitch);
    if (const auto it = switches.find(kEnableFeaturesSwitch);
        it != switches.end()) {
      // An empty name between two commas does nothing.
      base::ReplaceSubstringsAfterOffset(&it->second, 0,
                                         FILE_PATH_LITERAL("ForceXpTheme"),
                                         base::CommandLine::StringViewType());
    }
  }
}

AvatarChoice ParseAvatarChoice(const std::string& avatar) {
  return avatar == "always"  ? AvatarChoice::kAlways
         : avatar == "never" ? AvatarChoice::kNever
                             : AvatarChoice::kAsInEra;
}

FlashChoice GetFlashChoice() {
  const std::string flash = GetLook().flash;
  return flash == "ask"      ? FlashChoice::kAsk
         : flash == "always" ? FlashChoice::kAlways
                             : FlashChoice::kOff;
}

ControlsStyle GetControlsStyle() {
  const std::string controls = GetLook().controls;
  return controls == "windows"           ? ControlsStyle::kWindows
         : controls == "chrome"          ? ControlsStyle::kChrome
         : controls == "modern"          ? ControlsStyle::kModern
         : Numbers().windows_controls    ? ControlsStyle::kWindows
         : Numbers().old_chrome_controls ? ControlsStyle::kChrome
                                         : ControlsStyle::kModern;
}

WindowFrame ParseWindowFrame(const std::string& frame) {
  return frame == "windows" ? WindowFrame::kWindows
         : frame == "blue"  ? WindowFrame::kBlue
                            : WindowFrame::kWindows10;
}

}  // namespace classic
