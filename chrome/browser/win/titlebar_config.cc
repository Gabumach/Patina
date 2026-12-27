// Copyright 2016 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/win/titlebar_config.h"

#include <windows.h>

#include "base/command_line.h"
#include "base/win/windows_version.h"
#include "chrome/browser/themes/theme_service.h"
#include "chrome/browser/themes/theme_service_factory.h"
#include "chrome/browser/ui/browser.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/win/mica_titlebar.h"

// From Supermium: true when Chromium draws the titlebar itself. That's Windows 10+ unless
// --disable-windows10-custom-titlebar or --windows11-mica-titlebar is given, or whenever
// desktop composition is off. With either switch, Windows draws the frame: Aero glass/basic.
bool ShouldCustomDrawSystemTitlebar() {
  BOOL composition = FALSE;
  using DwmIsCompositionEnabledFunc = HRESULT(WINAPI*)(BOOL*);
  static const auto is_enabled = reinterpret_cast<DwmIsCompositionEnabledFunc>(
      ::GetProcAddress(::LoadLibraryW(L"dwmapi.dll"), "DwmIsCompositionEnabled"));
  if (!is_enabled || FAILED(is_enabled(&composition))) {
    return true;
  }
  static const bool custom_titlebar_disabled =
      base::CommandLine::InitializedForCurrentProcess() &&
      (base::CommandLine::ForCurrentProcess()->HasSwitch(
           "disable-windows10-custom-titlebar") ||
       base::CommandLine::ForCurrentProcess()->HasSwitch(
           "windows11-mica-titlebar"));
  return (!custom_titlebar_disabled &&
          base::win::GetVersion() >= base::win::Version::WIN10) ||
         !composition;
}

bool ShouldBrowserCustomDrawTitlebar(BrowserView* browser_view) {
  const BrowserWindowInterface::Type type = browser_view->browser()->GetType();
  return ShouldCustomDrawSystemTitlebar() ||
         !ShouldDefaultThemeUseMicaTitlebar() ||
         !ThemeServiceFactory::GetForProfile(browser_view->GetProfile())
              ->UsingSystemTheme() ||
         (type != BrowserWindowInterface::Type::TYPE_NORMAL &&
          type != BrowserWindowInterface::Type::TYPE_POPUP &&
          type != BrowserWindowInterface::Type::TYPE_DEVTOOLS);
}
