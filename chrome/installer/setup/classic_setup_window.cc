// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/installer/setup/classic_setup_window.h"

#include <commctrl.h>

#include <string>

#include "base/files/file_path.h"
#include "base/strings/strcat_win.h"
#include "base/strings/string_number_conversions_win.h"
#include "base/win/current_module.h"
#include "chrome/installer/setup/setup_resource.h"
#include "chrome/installer/util/conditional_work_item.h"
#include "chrome/installer/util/install_util.h"
#include "chrome/installer/util/installer_util_strings.h"
#include "chrome/installer/util/l10n_string_util.h"

namespace installer {

namespace {

constexpr wchar_t kWindowClass[] = L"GabuChromeSetup";

LRESULT CALLBACK WindowProc(HWND window,
                            UINT message,
                            WPARAM w_param,
                            LPARAM l_param) {
  switch (message) {
    case WM_CLOSE:
      // Only ~ClassicSetupWindow() may, with this number: stopping halfway
      // isn't possible.
      if (w_param == 1) {
        ::DestroyWindow(window);
      }
      return 0;
    case WM_DESTROY:
      ::PostQuitMessage(0);
      return 0;
    case WM_CTLCOLORSTATIC:
      ::SetBkMode(reinterpret_cast<HDC>(w_param), TRANSPARENT);
      return reinterpret_cast<LRESULT>(::GetSysColorBrush(COLOR_WINDOW));
  }
  return ::DefWindowProc(window, message, w_param, l_param);
}

std::wstring Title() {
  return base::StrCat({InstallUtil::GetDisplayName(), L" Installer"});
}

int ShowMessage(const std::wstring& text, UINT type) {
  return ::MessageBox(nullptr, text.c_str(), Title().c_str(),
                      type | MB_SETFOREGROUND);
}

}  // namespace

ClassicSetupWindow::ClassicSetupWindow() : thread_(this, "SetupWindow") {
  thread_.Start();
  is_ready_.Wait();
}

ClassicSetupWindow::~ClassicSetupWindow() {
  if (window_) {
    ::PostMessage(window_, WM_CLOSE, /*wParam=*/1, 0);
  }
  thread_.Join();
}

void ClassicSetupWindow::Run() {
  const INITCOMMONCONTROLSEX controls = {
      .dwSize = sizeof(controls),
      .dwICC = ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES};
  ::InitCommonControlsEx(&controls);

  const HINSTANCE instance = CURRENT_MODULE();
  const WNDCLASSEX window_class = {
      .cbSize = sizeof(window_class),
      .lpfnWndProc = &WindowProc,
      .hInstance = instance,
      .hIcon = ::LoadIcon(instance, MAKEINTRESOURCE(IDI_SETUP)),
      .hCursor = ::LoadCursor(nullptr, IDC_ARROW),
      .hbrBackground = ::GetSysColorBrush(COLOR_WINDOW),
      .lpszClassName = kWindowClass};
  ::RegisterClassEx(&window_class);

  HDC screen = ::GetDC(nullptr);
  const int dpi = ::GetDeviceCaps(screen, LOGPIXELSY);
  ::ReleaseDC(nullptr, screen);
  const auto scaled = [dpi](int size) { return ::MulDiv(size, dpi, 96); };

  constexpr DWORD kStyle = WS_POPUP | WS_CAPTION | WS_SYSMENU;
  RECT bounds = {0, 0, scaled(380), scaled(96)};
  ::AdjustWindowRectEx(&bounds, kStyle, /*bMenu=*/FALSE, /*dwExStyle=*/0);
  const int width = bounds.right - bounds.left;
  const int height = bounds.bottom - bounds.top;
  HWND window = ::CreateWindowEx(
      0, kWindowClass, Title().c_str(), kStyle,
      (::GetSystemMetrics(SM_CXSCREEN) - width) / 2,
      (::GetSystemMetrics(SM_CYSCREEN) - height) / 2, width, height, nullptr,
      nullptr, instance, nullptr);
  if (!window) {
    // Installs without it.
    is_ready_.Signal();
    return;
  }
  ::EnableMenuItem(::GetSystemMenu(window, /*bRevert=*/FALSE), SC_CLOSE,
                   MF_BYCOMMAND | MF_GRAYED);

  NONCLIENTMETRICS metrics = {.cbSize = sizeof(metrics)};
  ::SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0);
  HFONT font = ::CreateFontIndirect(&metrics.lfMessageFont);
  HWND text = ::CreateWindowEx(
      0, L"STATIC",
      base::StrCat({L"Installing ", InstallUtil::GetDisplayName(), L"..."})
          .c_str(),
      WS_CHILD | WS_VISIBLE | SS_NOPREFIX, scaled(20), scaled(20), scaled(340),
      scaled(20), window, nullptr, instance, nullptr);
  ::SendMessage(text, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
  HWND progress = ::CreateWindowEx(
      0, PROGRESS_CLASS, nullptr, WS_CHILD | WS_VISIBLE | PBS_MARQUEE,
      scaled(20), scaled(48), scaled(340), scaled(18), window, nullptr,
      instance, nullptr);
  ::SendMessage(progress, PBM_SETMARQUEE, TRUE, 0);

  ::ShowWindow(window, SW_SHOWNORMAL);
  ::SetForegroundWindow(window);
  window_ = window;
  is_ready_.Signal();

  MSG message;
  while (::GetMessage(&message, nullptr, 0, 0) > 0) {
    ::TranslateMessage(&message);
    ::DispatchMessage(&message);
  }
  ::DeleteObject(font);
}

bool WaitUntilBrowserIsClosed(const base::FilePath& target_path) {
  ConditionFileInUse is_open(target_path.Append(kChromeExe));
  while (is_open.ShouldRun()) {
    const std::wstring name = InstallUtil::GetDisplayName();
    if (ShowMessage(base::StrCat({name, L" is open. Close all its windows, then "
                                        L"choose Retry."}),
                    MB_RETRYCANCEL | MB_ICONINFORMATION) != IDRETRY) {
      return false;
    }
  }
  return true;
}

void ShowInstallResult(InstallStatus status) {
  if (InstallUtil::GetInstallReturnCode(status) == 0) {
    return;
  }
  int text = IDS_INSTALL_FAILED_BASE;
  switch (status) {
    case HIGHER_VERSION_EXISTS:
      text = IDS_INSTALL_HIGHER_VERSION_BASE;
      break;
    case SAME_VERSION_REPAIR_FAILED:
      text = IDS_SAME_VERSION_REPAIR_FAILED_BASE;
      break;
    case TEMP_DIR_FAILED:
      text = IDS_INSTALL_TEMP_DIR_FAILED_BASE;
      break;
    case INVALID_ARCHIVE:
      text = IDS_INSTALL_INVALID_ARCHIVE_BASE;
      break;
    default:
      break;
  }
  ShowMessage(base::StrCat({GetLocalizedString(text), L"\n\n(",
                            base::NumberToWString(static_cast<int>(status)),
                            L")"}),
              MB_ICONERROR);
}

}  // namespace installer
