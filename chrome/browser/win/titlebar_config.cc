// Copyright 2016 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/win/titlebar_config.h"

#include <windows.h>

#include "base/win/windows_version.h"
#include "chrome/browser/themes/theme_service.h"
#include "chrome/browser/themes/theme_service_factory.h"
#include "chrome/browser/ui/browser.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/win/mica_titlebar.h"
#include "chrome/grit/theme_resources.h"
#include "ui/base/theme_provider.h"
#include "ui/classic/look.h"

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
  // It can change while running, see ui/classic/look.h.
  const bool custom_titlebar_disabled =
      classic::GetWindowFrame() == classic::WindowFrame::kWindows;
  return (!custom_titlebar_disabled &&
          base::win::GetVersion() >= base::win::Version::WIN10) ||
         !composition;
}

namespace {

// 156 originally: only without a theme. Old Chromes also used Windows' frame
// for themes that have no picture for it.
bool CanThemeHaveWindowsFrame(Profile* profile) {
  const ThemeService* const service =
      ThemeServiceFactory::GetForProfile(profile);
  return service->UsingSystemTheme() ||
         (service->UsingExtensionTheme() &&
          !ThemeService::GetThemeProviderForProfile(profile).HasCustomImage(
              IDR_THEME_FRAME));
}

}  // namespace

bool ShouldBrowserCustomDrawTitlebar(BrowserView* browser_view) {
  const BrowserWindowInterface::Type type = browser_view->browser()->GetType();
  return ShouldCustomDrawSystemTitlebar() ||
         !ShouldDefaultThemeUseMicaTitlebar() ||
         !CanThemeHaveWindowsFrame(browser_view->GetProfile()) ||
         (type != BrowserWindowInterface::Type::TYPE_NORMAL &&
          type != BrowserWindowInterface::Type::TYPE_POPUP &&
          type != BrowserWindowInterface::Type::TYPE_DEVTOOLS);
}
