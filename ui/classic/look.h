// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_CLASSIC_LOOK_H_
#define UI_CLASSIC_LOOK_H_

#include <string>

#include "base/command_line.h"
#include "base/component_export.h"
#include "base/functional/callback_forward.h"

namespace classic {

// What's around the tabs.
enum class WindowFrame {
  kWindows10,  // The flat title bar that Chromium draws for Windows 10.
  kWindows,    // Windows' own, with Aero Glass if Windows has it. The default.
  kBlue,       // The one that Chrome drew itself, like on Windows XP.
};

// When the user's picture is left of the tabs.
enum class AvatarChoice {
  kAsInEra,  // If the era has it and there's more than one user.
  kAlways,
  kNever,
};

// What was chosen, as in the switches and flags. Empty: nothing.
struct Look {
  std::string era;     // "25"
  std::string brand;   // "chrome", "chromium"
  std::string frame;   // "windows", "blue", "flat"
  std::string avatar;  // "always", "never"
  std::string menus;   // "old", "native", "modern"
  std::string zoom;    // "icon", "bubble", "none"
  std::string devtools;  // "old", "modern"
  std::string flash;     // "ask", "always"
  std::string controls;  // "windows", "chrome", "modern"
  std::string tooltips;  // "windows", "modern"
  std::string tab_preview;  // "always", "never"
  std::string notifications;  // "old", "windows"
  std::string pdf;            // "old", "modern"
  // Pages of other eras: "new-tab=47,history=5,print=modern".
  std::string pages;
};

// What chrome://flags sets for the next start: #classic-era, #classic-brand,
// #window-frame, #classic-avatar, #classic-menus, #classic-zoom,
// #classic-devtools, #classic-flash, #classic-controls, #classic-pages,
// #classic-tooltips, #classic-tab-preview, #classic-notifications and
// #classic-pdf. The switches without "-flag" win:
// --classic-era=25
// --classic-brand=chrome
// --disable-windows10-custom-titlebar (Supermium's) or
// --enable-features=ForceXpTheme for the frame
// --classic-avatar=always
// --classic-menus=old, native or modern
// --classic-zoom=icon, bubble or none
// --classic-devtools=old or modern
// --classic-flash=ask or always
// --classic-controls=windows, chrome or modern
// --classic-pages=new-tab=47,history=5
// --classic-tooltips=windows or modern
// --classic-tab-preview=always or never
// --classic-notifications=old or windows
// --classic-pdf=old or modern
inline constexpr char kEraFlagSwitch[] = "classic-era-flag";
inline constexpr char kBrandFlagSwitch[] = "classic-brand-flag";
inline constexpr char kFrameFlagSwitch[] = "classic-frame-flag";
inline constexpr char kAvatarFlagSwitch[] = "classic-avatar-flag";
inline constexpr char kAvatarSwitch[] = "classic-avatar";
inline constexpr char kMenusFlagSwitch[] = "classic-menus-flag";
inline constexpr char kMenusSwitch[] = "classic-menus";
inline constexpr char kZoomFlagSwitch[] = "classic-zoom-flag";
inline constexpr char kZoomSwitch[] = "classic-zoom";
inline constexpr char kDevToolsFlagSwitch[] = "classic-devtools-flag";
inline constexpr char kDevToolsSwitch[] = "classic-devtools";
inline constexpr char kFlashFlagSwitch[] = "classic-flash-flag";
inline constexpr char kFlashSwitch[] = "classic-flash";
inline constexpr char kControlsFlagSwitch[] = "classic-controls-flag";
inline constexpr char kControlsSwitch[] = "classic-controls";
inline constexpr char kPagesFlagSwitch[] = "classic-pages-flag";
inline constexpr char kPagesSwitch[] = "classic-pages";
inline constexpr char kTooltipsFlagSwitch[] = "classic-tooltips-flag";
inline constexpr char kTooltipsSwitch[] = "classic-tooltips";
inline constexpr char kTabPreviewFlagSwitch[] = "classic-tab-preview-flag";
inline constexpr char kTabPreviewSwitch[] = "classic-tab-preview";
inline constexpr char kNotificationsFlagSwitch[] = "classic-notifications-flag";
inline constexpr char kNotificationsSwitch[] = "classic-notifications";
inline constexpr char kPdfFlagSwitch[] = "classic-pdf-flag";
inline constexpr char kPdfSwitch[] = "classic-pdf";
// Not a look: #classic-drm, for films that need Widevine.
inline constexpr char kDrmSwitch[] = "classic-drm";

// The look for the next LoadEra(). On any thread.
COMPONENT_EXPORT(UI_CLASSIC) Look GetLook();

// The flags were changed to this. What's different from before counts from now
// on, also when there's a switch for it.
COMPONENT_EXPORT(UI_CLASSIC) void SetLookFlags(const Look& flags);
// Called after that, to show it.
COMPONENT_EXPORT(UI_CLASSIC)
void SetLookChangedCallback(base::RepeatingClosure callback);

// Before a restart: takes out the switches that would bring back a look from
// before SetLookFlags().
COMPONENT_EXPORT(UI_CLASSIC)
void RemoveOldLookSwitches(base::CommandLine::SwitchMap& switches);

// The frame of the era in use. It can change while running.
COMPONENT_EXPORT(UI_CLASSIC) WindowFrame GetWindowFrame();
// For LoadEra().
WindowFrame ParseWindowFrame(const std::string& frame);

// The same for the picture.
COMPONENT_EXPORT(UI_CLASSIC) AvatarChoice GetAvatarChoice();
AvatarChoice ParseAvatarChoice(const std::string& avatar);

// "old": menus like in old Chromes.
// "native": today's items, but looking like the old ones of the era: as Windows
// draws them, or flat. "modern": Chromium's own. Both can change while running.
COMPONENT_EXPORT(UI_CLASSIC) bool HasOldMenus();      // The look.
// Or old, but flat and white: Material Design 1.
COMPONENT_EXPORT(UI_CLASSIC) bool HasFlatMenus();
COMPONENT_EXPORT(UI_CLASSIC) bool HasOldMenuItems();  // What's in them.

// What appears when you zoom a page. It can change while running.
enum class ZoomDisplay {
  kIconAndBubble,
  kBubble,  // The bubble, but no icon in the address bar.
  kNothing,
};
COMPONENT_EXPORT(UI_CLASSIC) ZoomDisplay GetZoomDisplay();

// Windows' own tooltips. If not: the ones that Chromium draws. It can change
// while running.
COMPONENT_EXPORT(UI_CLASSIC) bool HasNativeTooltips();

// The card with a picture of the page, under a tab with the mouse on it. If
// not: a tooltip with the title. It can change while running.
COMPONENT_EXPORT(UI_CLASSIC) bool HasTabPreview();

// The popups of sites and extensions: `notification_style` of the era, or 0 for
// today's way, which is Windows' own if it can. It can change while running.
COMPONENT_EXPORT(UI_CLASSIC) int GetNotificationStyle();

// The toolbar of the PDF viewer: `pdf_toolbar_style` of the era, or 0 for
// today's. Counts for PDFs that are opened from now on.
COMPONENT_EXPORT(UI_CLASSIC) int GetPdfToolbarStyle();

// Whether pages may use the Flash Player that's installed in Windows. Doesn't
// depend on the era. It can change while running.
enum class FlashChoice {
  kOff,
  kAsk,  // Every Flash waits for a click.
  kAlways,
};
COMPONENT_EXPORT(UI_CLASSIC) FlashChoice GetFlashChoice();

// Who draws the buttons, checkboxes, lists and so on in pages. It can change
// while running.
enum class ControlsStyle {
  kWindows,  // Windows, like in Chrome 5.
  kChrome,   // Chrome itself: gray with a light edge, from about 2013 to 2020.
  kModern,   // Today's.
};
COMPONENT_EXPORT(UI_CLASSIC) ControlsStyle GetControlsStyle();

}  // namespace classic

#endif  // UI_CLASSIC_LOOK_H_
