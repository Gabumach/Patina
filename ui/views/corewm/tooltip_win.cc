// Copyright 2013 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/views/corewm/tooltip_win.h"

#include "base/i18n/rtl.h"
#include "base/logging.h"
#include "base/strings/string_util_win.h"
#include "base/win/windowsx_shim.h"
#include "ui/aura/window.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/l10n/l10n_util_win.h"
#include "ui/display/display.h"
#include "ui/display/screen.h"
#include "ui/display/win/screen_win.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/system_fonts_win.h"
#include "ui/views/corewm/cursor_height_provider_win.h"
#include "ui/strings/grit/app_locale_settings.h"

namespace views::corewm {

TooltipWin::TooltipWin(HWND parent)
    : parent_hwnd_(parent), tooltip_hwnd_(nullptr), showing_(false) {
  memset(&toolinfo_, 0, sizeof(toolinfo_));
  toolinfo_.cbSize = sizeof(toolinfo_);
  toolinfo_.uFlags = TTF_IDISHWND | TTF_TRACK | TTF_ABSOLUTE;
  toolinfo_.uId = reinterpret_cast<UINT_PTR>(parent_hwnd_);
  toolinfo_.hwnd = parent_hwnd_;
  toolinfo_.lpszText = nullptr;
  toolinfo_.lpReserved = nullptr;
  SetRectEmpty(&toolinfo_.rect);
}

TooltipWin::~TooltipWin() {
  if (tooltip_hwnd_)
    DestroyWindow(tooltip_hwnd_);
}

bool TooltipWin::HandleNotify(int w_param, NMHDR* l_param, LRESULT* l_result) {
  if (tooltip_hwnd_ == nullptr)
    return false;

  switch (l_param->code) {
    case TTN_POP:
      showing_ = false;
      return true;
    case TTN_SHOW:
      *l_result = TRUE;
      PositionTooltip();
      showing_ = true;
      return true;
    default:
      break;
  }
  return false;
}

bool TooltipWin::EnsureTooltipWindow() {
  if (tooltip_hwnd_)
    return true;

  tooltip_hwnd_ =
      CreateWindowEx(WS_EX_TRANSPARENT | (base::i18n::IsRTL() ? WS_EX_LAYOUTRTL : 0),
                     TOOLTIPS_CLASS, nullptr, TTS_NOPREFIX | WS_POPUP, 0, 0, 0,
                     0, parent_hwnd_, nullptr, nullptr, nullptr);
  if (!tooltip_hwnd_) {
    PLOG(WARNING) << "tooltip creation failed, disabling tooltips";
    return false;
  }

  MaybeOverrideFont();

  SendMessage(tooltip_hwnd_, TTM_ADDTOOL, 0,
              reinterpret_cast<LPARAM>(&toolinfo_));
  return true;
}

void TooltipWin::PositionTooltip() {
  gfx::Point screen_point =
      display::win::GetScreenWin()->DIPToScreenPoint(anchor_point_);
  const int cursoroffset = GetCurrentCursorVisibleHeight();
  screen_point.Offset(0, cursoroffset);

  LRESULT tooltip_size = SendMessage(tooltip_hwnd_, TTM_GETBUBBLESIZE, 0,
                                     reinterpret_cast<LPARAM>(&toolinfo_));
  const gfx::Size size(LOWORD(tooltip_size), HIWORD(tooltip_size));

  const display::Display display(
      display::Screen::Get()->GetDisplayNearestPoint(anchor_point_));

  gfx::Rect tooltip_bounds(screen_point, size);
  // Align the center of the tooltip with the position when the tooltip is not
  // following the cursor.
  if (trigger_ == TooltipTrigger::kKeyboard)
    tooltip_bounds.Offset(-size.width() / 2, 0);
  else if (base::i18n::IsRTL())
    tooltip_bounds.Offset(-size.width(), 0);
  tooltip_bounds.AdjustToFit(display::win::GetScreenWin()->DIPToScreenRect(
      parent_hwnd_, display.work_area()));
  SetWindowPos(tooltip_hwnd_, nullptr, tooltip_bounds.x(), tooltip_bounds.y(),
               0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

  MaybeOverrideFont();
}

  static int AdjustFontSize(int lf_height, int size_delta) {
    // Extract out the sign of |lf_height| - we'll add it back later.
    const int lf_sign = lf_height < 0 ? -1 : 1;
    lf_height = std::abs(lf_height);

    // Apply the size adjustment.
    lf_height += size_delta;

    // Make sure |lf_height| is not smaller than allowed min allowed font size.
    int min_font_size = 0;
    lf_height = std::max(min_font_size, lf_height);

    // Add back the sign.
    return lf_sign * lf_height;
  }

  static void AdjustLOGFONT(const gfx::win::FontAdjustment& font_adjustment,
                            LOGFONT* logfont) {
    DCHECK_GT(font_adjustment.font_scale, 0.0);
    LONG new_height =
        base::ClampRound<LONG>(logfont->lfHeight * font_adjustment.font_scale);
    if (logfont->lfHeight && !new_height)
      new_height = logfont->lfHeight > 0 ? 1 : -1;
    logfont->lfHeight = new_height;
    if (!font_adjustment.font_family_override.empty()) {
      auto result = wcscpy_s(logfont->lfFaceName,
                             font_adjustment.font_family_override.c_str());
      DCHECK_EQ(0, result) << "Font name "
                           << font_adjustment.font_family_override
                           << " cannot be copied into LOGFONT structure.";
    }
  }

HFONT AdjustExistingSystemFont(HFONT existing_font,
                                    const gfx::win::FontAdjustment& font_adjustment) {
  LOGFONT logfont;
  auto result = GetObject(existing_font, sizeof(logfont), &logfont);
  DCHECK(result);

  // Make the necessary adjustments.
  AdjustLOGFONT(font_adjustment, &logfont);

  // Cap at minimum font size.
  logfont.lfHeight = AdjustFontSize(logfont.lfHeight, 0);

  // Create the Font object.
  return ::CreateFontIndirect(&logfont);
}

bool NeedOverrideDefaultUIFont(std::wstring* override_font_family,
                               double* font_size_scaler) {
  // This is rather simple-minded to deal with the UI font size
  // issue for some Indian locales (ml, bn, hi) for which
  // the default Windows fonts are too small to be legible.  For those
  // locales, IDS_UI_FONT_FAMILY is set to an actual font family to
  // use while for other locales, it's set to 'default'.
  std::wstring ui_font_family = l10n_util::GetWideString(IDS_UI_FONT_FAMILY);
  int scaler100;
  if (!base::StringToInt(l10n_util::GetStringUTF16(IDS_UI_FONT_SIZE_SCALER),
                         &scaler100))
    return false;

  // We use the OS default in two cases:
  // 1) The resource bundle has 'default' and '100' for font family and
  //    font scaler.
  // 2) The resource bundle is not available for some reason and
  //    ui_font_family is empty.
  if ((ui_font_family == L"default" && scaler100 == 100) ||
      ui_font_family.empty())
    return false;

  if (override_font_family && ui_font_family != L"default")
    override_font_family->swap(ui_font_family);
  if (font_size_scaler)
    *font_size_scaler = scaler100 / 100.0;
  return true;
}

void TooltipWin::MaybeOverrideFont() {
  gfx::win::FontAdjustment font_adjustment;
  const HFONT old_font = GetWindowFont(tooltip_hwnd_);

  // Determine if we need to override the font.
  if ((!override_font_.get() || override_font_.get() != old_font) &&
      NeedOverrideDefaultUIFont(
          &font_adjustment.font_family_override, &font_adjustment.font_scale)) {
    // Determine if we need to regenerate the font.
    // There are a number of situations under which Windows can replace the
    // font in a tooltip, but we don't actually need to regenerate our override
    // font unless the underlying text/DPI scale of the window has changed.
    const float current_scale =
        display::win::GetScreenWin()->GetScaleFactorForHWND(tooltip_hwnd_);
    if (!override_font_.get() || current_scale != override_scale_) {
      override_font_.reset(
          AdjustExistingSystemFont(old_font, font_adjustment));
      override_scale_ = current_scale;
    }

    // Override the font in the tooltip.
    SetWindowFont(tooltip_hwnd_, override_font_.get(), FALSE);
  }
}

int TooltipWin::GetMaxWidth(const gfx::Point& location) const {
  const gfx::Point screen_point =
      display::win::GetScreenWin()->DIPToScreenPoint(location);
  display::Display display(
      display::Screen::Get()->GetDisplayNearestPoint(screen_point));
  const gfx::Rect monitor_bounds = display.bounds();
  return (monitor_bounds.width() + 1) / 2;
}

void TooltipWin::Update(aura::Window* window,
                        const std::u16string& tooltip_text,
                        const gfx::Point& position,
                        const TooltipTrigger trigger) {
  if (!EnsureTooltipWindow())
    return;

  // See comment in header for details on why `anchor_point_` and `trigger_` are
  // needed here.
  anchor_point_ = position + window->GetBoundsInScreen().OffsetFromOrigin();
  trigger_ = trigger;

  std::u16string adjusted_text(tooltip_text);
  base::i18n::AdjustStringForLocaleDirection(&adjusted_text);
  toolinfo_.lpszText = base::as_writable_wcstr(adjusted_text);
  SendMessage(tooltip_hwnd_, TTM_SETTOOLINFO, 0,
              reinterpret_cast<LPARAM>(&toolinfo_));

  int max_width = GetMaxWidth(anchor_point_);
  SendMessage(tooltip_hwnd_, TTM_SETMAXTIPWIDTH, 0, max_width);
}

void TooltipWin::Show() {
  if (!EnsureTooltipWindow())
    return;

  SendMessage(tooltip_hwnd_, TTM_TRACKACTIVATE, TRUE,
              reinterpret_cast<LPARAM>(&toolinfo_));

  // Bring the window to the front.
  SetWindowPos(tooltip_hwnd_, HWND_TOPMOST, 0, 0, 0, 0,
               SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOOWNERZORDER | SWP_NOSIZE);
}

void TooltipWin::Hide() {
  if (!tooltip_hwnd_)
    return;

  SendMessage(tooltip_hwnd_, TTM_TRACKACTIVATE, FALSE,
              reinterpret_cast<LPARAM>(&toolinfo_));
}

bool TooltipWin::IsVisible() {
  return showing_;
}

}  // namespace views::corewm
