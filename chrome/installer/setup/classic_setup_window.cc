// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/installer/setup/classic_setup_window.h"

#include <objbase.h>

#include <commctrl.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <array>

#include "base/files/file_path.h"
#include "base/logging.h"
#include "base/strings/strcat_win.h"
#include "base/strings/string_number_conversions_win.h"
#include "base/win/current_module.h"
#include "base/win/scoped_gdi_object.h"
#include "base/win/shlwapi.h"
#include "chrome/installer/setup/setup_resource.h"
#include "chrome/installer/util/conditional_work_item.h"
#include "chrome/installer/util/install_util.h"
#include "chrome/installer/util/installer_util_strings.h"
#include "chrome/installer/util/l10n_string_util.h"

namespace installer {

namespace {

using Microsoft::WRL::ComPtr;

constexpr UINT kCloseMessage = WM_APP + 1;
constexpr UINT kErrorMessage = WM_APP + 2;
// As in Omaha's worker/ui.h.
constexpr LPARAM kMarqueeUpdateMs = 75;

struct EraChoice {
  const char* name;
  int button;
  int picture;
};
constexpr auto kEras = std::to_array<EraChoice>({
    {"5", IDC_ERA_5, IDR_ERA_5},
    {"14", IDC_ERA_14, IDR_ERA_14},
    {"25", IDC_ERA_25, IDR_ERA_25},
    {"47", IDC_ERA_47, IDR_ERA_47},
    {"66", IDC_ERA_66, IDR_ERA_66},
});

struct BrandChoice {
  std::string_view name;
  int button;
};

constexpr auto kBrands = std::to_array<BrandChoice>({
    {"", IDC_BRAND_PATINA},
    {"chromium", IDC_BRAND_CHROMIUM},
    {"chrome", IDC_BRAND_CHROME},
});

std::wstring Title() {
  return base::StrCat({InstallUtil::GetDisplayName(), L" Installer"});
}

int ShowMessage(const std::wstring& text, UINT type) {
  return ::MessageBox(nullptr, text.c_str(), Title().c_str(),
                      type | MB_SETFOREGROUND);
}

// Title, icon, and in the middle of the screen's free part.
void SetUpWindow(HWND window) {
  ::SetWindowText(window, Title().c_str());
  for (const int size : {ICON_SMALL, ICON_BIG}) {
    const bool is_big = size == ICON_BIG;
    ::SendMessage(
        window, WM_SETICON, size,
        reinterpret_cast<LPARAM>(::LoadImage(
            CURRENT_MODULE(), MAKEINTRESOURCE(IDI_SETUP), IMAGE_ICON,
            ::GetSystemMetrics(is_big ? SM_CXICON : SM_CXSMICON),
            ::GetSystemMetrics(is_big ? SM_CYICON : SM_CYSMICON), LR_SHARED)));
  }
  RECT screen = {};
  RECT bounds = {};
  if (::SystemParametersInfo(SPI_GETWORKAREA, 0, &screen, 0) &&
      ::GetWindowRect(window, &bounds)) {
    ::SetWindowPos(
        window, nullptr,
        (screen.left + screen.right - (bounds.right - bounds.left)) / 2,
        (screen.top + screen.bottom - (bounds.bottom - bounds.top)) / 2, 0, 0,
        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
  }
}

// A PNG file in setup.rc, in another size.
base::win::ScopedGDIObject<HBITMAP> LoadPicture(int id, SIZE size) {
  base::win::ScopedGDIObject<HBITMAP> bitmap;
  const HRSRC resource =
      ::FindResource(CURRENT_MODULE(), MAKEINTRESOURCE(id), RT_RCDATA);
  const HGLOBAL data =
      resource ? ::LoadResource(CURRENT_MODULE(), resource) : nullptr;
  if (!data) {
    return bitmap;
  }
  ComPtr<IStream> stream;
  stream.Attach(
      ::SHCreateMemStream(static_cast<const BYTE*>(::LockResource(data)),
                          ::SizeofResource(CURRENT_MODULE(), resource)));
  // The first version of the factory: Windows 7 has no newer one.
  ComPtr<IWICImagingFactory> factory;
  ComPtr<IWICBitmapDecoder> decoder;
  ComPtr<IWICBitmapFrameDecode> frame;
  ComPtr<IWICBitmapScaler> scaler;
  ComPtr<IWICFormatConverter> pixels;
  if (!stream ||
      FAILED(::CoCreateInstance(CLSID_WICImagingFactory1, nullptr,
                                CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory))) ||
      FAILED(factory->CreateDecoderFromStream(
          stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder)) ||
      FAILED(decoder->GetFrame(0, &frame)) ||
      FAILED(factory->CreateFormatConverter(&pixels)) ||
      FAILED(pixels->Initialize(frame.Get(), GUID_WICPixelFormat32bppBGR,
                                WICBitmapDitherTypeNone, nullptr, 0,
                                WICBitmapPaletteTypeCustom)) ||
      FAILED(factory->CreateBitmapScaler(&scaler)) ||
      FAILED(scaler->Initialize(pixels.Get(), size.cx, size.cy,
                                WICBitmapInterpolationModeFant))) {
    LOG(ERROR) << "Can't show picture " << id;
    return bitmap;
  }
  const BITMAPINFO info = {.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER),
                                         .biWidth = size.cx,
                                         .biHeight = -size.cy,  // Top down.
                                         .biPlanes = 1,
                                         .biBitCount = 32,
                                         .biCompression = BI_RGB}};
  void* bits = nullptr;
  bitmap.reset(
      ::CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &bits, nullptr, 0));
  if (bitmap.is_valid() &&
      FAILED(scaler->CopyPixels(nullptr, size.cx * 4, size.cx * size.cy * 4,
                                static_cast<BYTE*>(bits)))) {
    bitmap.reset();
  }
  return bitmap;
}

// The question's state, on the stack of AskForClassicLook().
struct EraQuestion {
  ClassicChoice choice;
  base::win::ScopedGDIObject<HBITMAP> picture;
};

void ShowPicture(HWND window, EraQuestion& question) {
  for (const EraChoice& choice : kEras) {
    if (choice.name != question.choice.era) {
      continue;
    }
    HWND control = ::GetDlgItem(window, IDC_ERA_PICTURE);
    RECT bounds = {};
    ::GetClientRect(control, &bounds);
    base::win::ScopedGDIObject<HBITMAP> picture =
        LoadPicture(choice.picture, {bounds.right, bounds.bottom});
    ::SendMessage(control, STM_SETIMAGE, IMAGE_BITMAP,
                  reinterpret_cast<LPARAM>(picture.get()));
    // Only now: the control used the old one until here.
    question.picture = std::move(picture);
  }
}

INT_PTR CALLBACK EraDialogProc(HWND window,
                               UINT message,
                               WPARAM w_param,
                               LPARAM l_param) {
  if (message == WM_INITDIALOG) {
    ::SetWindowLongPtr(window, DWLP_USER, l_param);
  }
  auto* const question =
      reinterpret_cast<EraQuestion*>(::GetWindowLongPtr(window, DWLP_USER));
  if (!question) {
    return FALSE;
  }
  switch (message) {
    case WM_INITDIALOG: {
      SetUpWindow(window);
      for (const BrandChoice& choice : kBrands) {
        ::CheckDlgButton(window, choice.button,
                         choice.name == question->choice.brand ? BST_CHECKED
                                                               : BST_UNCHECKED);
      }
      ::CheckDlgButton(
          window, IDC_SHORTCUT_DESKTOP,
          question->choice.shortcut_on_desktop ? BST_CHECKED : BST_UNCHECKED);
      ::CheckDlgButton(window, IDC_SHORTCUT_START_MENU,
                       question->choice.shortcut_in_start_menu ? BST_CHECKED
                                                               : BST_UNCHECKED);
      const EraChoice* checked = nullptr;
      for (const EraChoice& choice : kEras) {
        if (choice.name == question->choice.era) {
          checked = &choice;
        }
      }
      if (!checked) {
        // Someone's own look from before. None is checked, and it stays unless
        // another one is chosen.
        return TRUE;
      }
      ::CheckRadioButton(window, IDC_ERA_5, IDC_ERA_66, checked->button);
      ShowPicture(window, *question);
      ::SetFocus(::GetDlgItem(window, checked->button));
      return FALSE;  // The focus is set.
    }
    case WM_COMMAND: {
      const int id = LOWORD(w_param);
      if (id == IDOK || id == IDCANCEL) {
        question->choice.shortcut_on_desktop =
            ::IsDlgButtonChecked(window, IDC_SHORTCUT_DESKTOP) == BST_CHECKED;
        question->choice.shortcut_in_start_menu =
            ::IsDlgButtonChecked(window, IDC_SHORTCUT_START_MENU) ==
            BST_CHECKED;
        ::EndDialog(window, id);
        return TRUE;
      }
      for (const EraChoice& choice : kEras) {
        if (choice.button == id && HIWORD(w_param) == BN_CLICKED) {
          question->choice.era = choice.name;
          ShowPicture(window, *question);
          return TRUE;
        }
      }
      for (const BrandChoice& choice : kBrands) {
        if (choice.button == id && HIWORD(w_param) == BN_CLICKED) {
          question->choice.brand = choice.name;
          return TRUE;
        }
      }
      return FALSE;
    }
  }
  return FALSE;
}

}  // namespace

std::optional<ClassicChoice> AskForClassicLook(const ClassicChoice& current) {
  EraQuestion question = {.choice = current};
  const INT_PTR result =
      ::DialogBoxParam(CURRENT_MODULE(), MAKEINTRESOURCE(IDD_ERA), nullptr,
                       &EraDialogProc, reinterpret_cast<LPARAM>(&question));
  if (result == IDCANCEL) {
    return std::nullopt;
  }
  // If the window can't be shown, it installs with the usual look.
  PLOG_IF(ERROR, result != IDOK) << "Can't ask for the look";
  return question.choice;
}

ClassicSetupWindow::ClassicSetupWindow() : thread_(this, "SetupWindow") {
  thread_.Start();
  is_ready_.Wait();
}

ClassicSetupWindow::~ClassicSetupWindow() {
  if (window_ && error_.empty()) {
    ::PostMessage(window_, kCloseMessage, 0, 0);
  }
  if (!thread_.HasBeenJoined()) {
    thread_.Join();
  }
}

void ClassicSetupWindow::ShowResult(InstallStatus status) {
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
  error_ =
      base::StrCat({GetLocalizedString(text), L" Error code = ",
                    base::NumberToWString(static_cast<int>(status)), L"."});
  if (!window_) {
    ShowMessage(error_, MB_ICONERROR);
    return;
  }
  ::PostMessage(window_, kErrorMessage, 0, 0);
  thread_.Join();
}

void ClassicSetupWindow::Run() {
  const INITCOMMONCONTROLSEX controls = {
      .dwSize = sizeof(controls),
      .dwICC = ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES};
  ::InitCommonControlsEx(&controls);
  HWND window = ::CreateDialogParam(
      CURRENT_MODULE(), MAKEINTRESOURCE(IDD_PROGRESS), nullptr,
      &ClassicSetupWindow::DialogProc, reinterpret_cast<LPARAM>(this));
  PLOG_IF(ERROR, !window) << "Can't show the window";
  window_ = window;
  if (window) {
    ::ShowWindow(window, SW_SHOWNORMAL);
    ::SetForegroundWindow(window);
  }
  is_ready_.Signal();
  if (!window) {
    return;  // Installs without it.
  }
  MSG message;
  while (::GetMessage(&message, nullptr, 0, 0) > 0) {
    if (!::IsDialogMessage(window, &message)) {
      ::TranslateMessage(&message);
      ::DispatchMessage(&message);
    }
  }
}

// static
INT_PTR CALLBACK ClassicSetupWindow::DialogProc(HWND window,
                                                UINT message,
                                                WPARAM w_param,
                                                LPARAM l_param) {
  if (message == WM_INITDIALOG) {
    ::SetWindowLongPtr(window, DWLP_USER, l_param);
  }
  const auto* const self = reinterpret_cast<ClassicSetupWindow*>(
      ::GetWindowLongPtr(window, DWLP_USER));
  const auto show = [window](int id, bool is_shown) {
    ::ShowWindow(::GetDlgItem(window, id), is_shown ? SW_SHOW : SW_HIDE);
  };
  switch (message) {
    case WM_INITDIALOG:
      SetUpWindow(window);
      show(IDC_ERROR_TEXT, false);
      show(IDC_CLOSE, false);
      ::SetDlgItemText(
          window, IDC_INSTALLER_STATE_TEXT,
          base::StrCat({L"Installing ", InstallUtil::GetDisplayName(), L"..."})
              .c_str());
      ::SendDlgItemMessage(window, IDC_PROGRESS, PBM_SETMARQUEE, TRUE,
                           kMarqueeUpdateMs);
      // Stopping halfway isn't possible, and wasn't in the old one.
      ::EnableMenuItem(::GetSystemMenu(window, /*bRevert=*/FALSE), SC_CLOSE,
                       MF_BYCOMMAND | MF_GRAYED);
      return TRUE;
    case kErrorMessage:
      show(IDC_INSTALLER_STATE_TEXT, false);
      show(IDC_PROGRESS, false);
      ::SetDlgItemText(window, IDC_ERROR_TEXT, self->error_.c_str());
      show(IDC_ERROR_TEXT, true);
      show(IDC_CLOSE, true);
      ::EnableMenuItem(::GetSystemMenu(window, /*bRevert=*/FALSE), SC_CLOSE,
                       MF_BYCOMMAND | MF_ENABLED);
      ::SendMessage(window, DM_SETDEFID, IDC_CLOSE, 0);
      ::SetFocus(::GetDlgItem(window, IDC_CLOSE));
      ::SetForegroundWindow(window);
      return TRUE;
    case WM_COMMAND:
      // IDCANCEL is Esc or the title bar's button.
      if ((LOWORD(w_param) == IDC_CLOSE || LOWORD(w_param) == IDCANCEL) &&
          ::IsWindowVisible(::GetDlgItem(window, IDC_CLOSE))) {
        ::DestroyWindow(window);
      }
      return TRUE;
    case kCloseMessage:
      ::DestroyWindow(window);
      return TRUE;
    case WM_DESTROY:
      ::PostQuitMessage(0);
      return TRUE;
  }
  return FALSE;
}

bool WaitUntilBrowserIsClosed(const base::FilePath& target_path) {
  ConditionFileInUse is_open(target_path.Append(kChromeExe));
  while (is_open.ShouldRun()) {
    const std::wstring name = InstallUtil::GetDisplayName();
    if (ShowMessage(base::StrCat({name,
                                  L" is open. Close all its windows, then "
                                  L"choose Retry."}),
                    MB_RETRYCANCEL | MB_ICONINFORMATION) != IDRETRY) {
      return false;
    }
  }
  return true;
}

}  // namespace installer
