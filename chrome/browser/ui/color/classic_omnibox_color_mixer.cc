// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/color/classic_omnibox_color_mixer.h"

#include <windows.h>

#include "build/build_config.h"
#include "chrome/browser/themes/theme_properties.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "skia/ext/skia_utils_win.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/look.h"
#include "ui/color/color_id.h"
#include "ui/color/color_mixer.h"
#include "ui/color/color_provider.h"
#include "ui/color/color_provider_key.h"
#include "ui/color/color_recipe.h"
#include "ui/gfx/color_utils.h"

namespace {

// Chrome 5: color_utils::GetSysSkColor(). It used the colors set in Windows
// (Control Panel) instead of choosing its own.
SkColor GetSysSkColor(int which) {
  return skia::COLORREFToSkColor(::GetSysColor(which));
}

// Chrome 5: color_utils::GetReadableColor(). Returns `color`, or the same color
// with dark and light swapped if that is easier to read on `background`.
SkColor GetReadableColor(SkColor color, SkColor background) {
  color_utils::HSL hsl;
  color_utils::SkColorToHSL(color, &hsl);
  hsl.l = 1.0 - hsl.l;
  const SkColor swapped = color_utils::HSLToSkColor(hsl, SK_AlphaOPAQUE);
  return color_utils::GetContrastRatio(color, background) >=
                 color_utils::GetContrastRatio(swapped, background)
             ? color
             : swapped;
}

// Chrome 5: AlphaBlend(front, back, alpha), where alpha is 0-255. 156's version
// of the same function calls the last argument an SkAlpha.
SkColor Blend(SkColor front, SkColor back, SkAlpha alpha) {
  return color_utils::AlphaBlend(front, back, alpha);
}

}  // namespace

void AddClassicOmniboxColorMixer(ui::ColorProvider* provider,
                                 const ui::ColorProviderKey& key) {
  ui::ColorMixer& mixer = provider->AddMixer();

  // The address bar. Chrome 5: LocationBarView::GetColor(is_secure = false, ..)
  // The yellow for secure pages is in classic_location_bar_parts.h.
  const SkColor window = GetSysSkColor(COLOR_WINDOW);
  const SkColor text = GetSysSkColor(COLOR_WINDOWTEXT);
  const SkColor highlight = GetSysSkColor(COLOR_HIGHLIGHT);
  const SkColor highlight_text = GetSysSkColor(COLOR_HIGHLIGHTTEXT);

  mixer[kColorLocationBarBackground] = {window};
  mixer[kColorLocationBarBackgroundHovered] = {window};
  mixer[kColorOmniboxText] = {text};
  mixer[kColorOmniboxTextDimmed] = {Blend(text, window, SkAlpha{128})};
  mixer[kColorOmniboxSelectionBackground] = {highlight};
  mixer[kColorOmniboxSelectionForeground] = {highlight_text};
  // The company name next to the lock.
  mixer[kColorOmniboxSecurityChipSecure] = {
      GetReadableColor(SkColorSetRGB(0, 153, 51), window)};
  // "https" when the certificate is bad.
  mixer[kColorOmniboxSecurityChipDangerous] = {
      GetReadableColor(SkColorSetRGB(200, 0, 0), window)};

  // Info bars. What's really behind the text is painted by classic_infobar.cc.
  mixer[kColorInfoBarBackground] = {
      SkColor{classic::Numbers().info_bar_warning_top_color}};
  mixer[kColorInfoBarForeground] = {SK_ColorBLACK};

  // Dialogs: black text, and what's selected in it. 156 originally: dark gray.
  mixer[ui::kColorDialogForeground] = {text};
  mixer[ui::kColorLabelForeground] = {text};
  mixer[ui::kColorTextfieldForeground] = {text};
  for (const ui::ColorId id : {ui::kColorTextfieldSelectionBackground,
                               ui::kColorLabelSelectionBackground}) {
    mixer[id] = {SkColor{classic::Numbers().text_selection_color}};
  }
  for (const ui::ColorId id : {ui::kColorTextfieldSelectionForeground,
                               ui::kColorLabelSelectionForeground}) {
    mixer[id] = {SkColor{classic::Numbers().text_selection_text_color}};
  }
#if BUILDFLAG(IS_WIN)
  // Links: Windows' blue, and red while pressed. Chrome 5: Link::Init().
  for (const ui::ColorId id :
       {ui::kColorLinkForeground, ui::kColorLinkForegroundDefault}) {
    mixer[id] = {ui::kColorNativeHotlight};
  }
  for (const ui::ColorId id : {ui::kColorLinkForegroundPressed,
                               ui::kColorLinkForegroundPressedDefault}) {
    mixer[id] = {SkColorSetRGB(200, 0, 0)};
  }
#endif

  // The line under the toolbar. Chrome 5: ResourceBundle::
  // toolbar_separator_color.
  mixer[kColorToolbarContentAreaSeparator] = {
      SkColor{classic::Numbers().toolbar_line_color}};

  // The folders in the bookmark editor. Chrome 5 used Windows' own tree.
  mixer[ui::kColorTreeBackground] = {window};
  mixer[ui::kColorTreeNodeForeground] = {text};
  mixer[ui::kColorTableBackground] = {window};
  mixer[ui::kColorTableForeground] = {text};
  mixer[ui::kColorTableBackgroundSelectedFocused] = {highlight};
  mixer[ui::kColorTableForegroundSelectedFocused] = {highlight_text};
  mixer[ui::kColorTableBackgroundSelectedUnfocused] = {
      GetSysSkColor(COLOR_BTNFACE)};
  mixer[ui::kColorTableForegroundSelectedUnfocused] = {text};
  mixer[ui::kColorTreeNodeBackgroundSelectedFocused] = {highlight};
  mixer[ui::kColorTreeNodeForegroundSelectedFocused] = {highlight_text};
  mixer[ui::kColorTreeNodeBackgroundSelectedUnfocused] = {
      GetSysSkColor(COLOR_BTNFACE)};
  mixer[ui::kColorTreeNodeForegroundSelectedUnfocused] = {text};

  // Menus. Chrome 5 let Windows draw them; these are the same colors for the
  // parts that 156 still draws itself.
  if (classic::HasOldMenus()) {
    const SkColor menu_text = GetSysSkColor(COLOR_MENUTEXT);
    mixer[ui::kColorMenuBackground] = {SkColorSetRGB(240, 240, 240)};
    mixer[ui::kColorMenuBorder] = {SkColorSetRGB(160, 160, 160)};
    mixer[ui::kColorMenuItemForeground] = {menu_text};
    mixer[ui::kColorMenuItemForegroundSecondary] = {menu_text};
    mixer[ui::kColorMenuItemForegroundSelected] = {menu_text};
    mixer[ui::kColorMenuItemForegroundDisabled] = {
        GetSysSkColor(COLOR_GRAYTEXT)};
  }

  // Chrome 66: menu_config.cc and common_theme.cc.
  if (classic::HasFlatMenus()) {
    mixer[ui::kColorMenuBackground] = {SK_ColorWHITE};
    mixer[ui::kColorMenuBorder] = {SkColorSetRGB(0xBA, 0xBA, 0xBA)};
    mixer[ui::kColorMenuSeparator] = {SkColorSetRGB(0xE9, 0xE9, 0xE9)};
    mixer[ui::kColorMenuItemBackgroundSelected] = {
        SkColor{classic::Numbers().flat_menu_selected_color}};
    mixer[ui::kColorMenuIcon] = {SkColorSetRGB(0x5A, 0x5A, 0x5A)};
    mixer[ui::kColorMenuItemForeground] = {SK_ColorBLACK};
    mixer[ui::kColorMenuItemForegroundSelected] = {
        SkColor{classic::Numbers().flat_menu_selected_text_color}};
    mixer[ui::kColorMenuItemForegroundSecondary] = {
        SkColorSetRGB(0x96, 0x96, 0x96)};
    mixer[ui::kColorMenuItemForegroundDisabled] = {
        SkColorSetRGB(0xA1, 0xA1, 0x92)};
  }

  // Text on the bookmark bar, if the theme has no color for it. Chrome 5:
  // kDefaultColorBookmarkText.
  SkColor theme_color;
  if (!key.custom_theme ||
      !key.custom_theme->GetColor(ThemeProperties::COLOR_BOOKMARK_TEXT,
                                  &theme_color)) {
    mixer[kColorBookmarkBarForeground] = {
        SkColor{classic::Numbers().bookmark_text_color}};
  }

  // The download shelf. Its text has the bookmark bar's color, themes too.
  mixer[kColorDownloadShelfBackground] = {kColorToolbar};
  mixer[kColorDownloadShelfForeground] = {kColorBookmarkBarForeground};
  mixer[kColorDownloadItemForegroundDisabled] = {SkColorSetRGB(171, 192, 212)};
  mixer[kColorDownloadShelfContentAreaSeparator] = {
      SkColor{classic::Numbers().download_shelf_line_color}};

  // The address of a link at the bottom. Chrome 5: StatusView::Paint(), the
  // toolbar's color, and the tabs' text color halfway to that. 156 originally:
  // the color of the tabs in the background.
  for (const auto id : {kColorStatusBubbleBackgroundFrameActive,
                        kColorStatusBubbleBackgroundFrameInactive}) {
    mixer[id] = {kColorToolbar};
  }
  for (const auto id : {kColorStatusBubbleForegroundFrameActive,
                        kColorStatusBubbleForegroundFrameInactive}) {
    mixer[id] = ui::AlphaBlend(kColorTabForegroundActiveFrameActive,
                               kColorToolbar, SkAlpha{128});
  }

  // The suggestion list. Chrome 5: GetColor(state, kind) in
  // autocomplete_popup_contents_view.cc.
  const SkColor hovered = Blend(highlight, window, SkAlpha{64});
  mixer[kColorOmniboxResultsBackground] = {window};
  mixer[kColorOmniboxResultsBackgroundSelected] = {highlight};
  mixer[kColorOmniboxResultsBackgroundHovered] = {hovered};
  mixer[kColorOmniboxResultsTextSelected] = {highlight_text};
  mixer[kColorOmniboxResultsTextDimmed] = {Blend(text, window, SkAlpha{128})};
  mixer[kColorOmniboxResultsTextDimmedSelected] = {
      Blend(highlight_text, highlight, SkAlpha{128})};
  const SkColor url = SkColorSetRGB(0, 128, 0);
  mixer[kColorOmniboxResultsUrl] = {GetReadableColor(url, window)};
  mixer[kColorOmniboxResultsUrlSelected] = {GetReadableColor(url, highlight)};
  // Chrome 66: GetOmniboxColor() and native_theme_win.cc.
  if (classic::Numbers().suggestions_are_gray) {
    const SkColor blue = SkColorSetRGB(0x33, 0x67, 0xD6);
    mixer[kColorOmniboxResultsBackgroundSelected] = {
        SkColorSetRGB(0xE6, 0xE6, 0xE6)};
    mixer[kColorOmniboxResultsBackgroundHovered] = {
        SkColorSetRGB(0xF2, 0xF2, 0xF2)};
    mixer[kColorOmniboxResultsTextSelected] = {text};
    mixer[kColorOmniboxResultsTextDimmedSelected] = {
        Blend(text, window, SkAlpha{128})};
    mixer[kColorOmniboxResultsUrl] = {blue};
    mixer[kColorOmniboxResultsUrlSelected] = {blue};
  }
  if (classic::Numbers().dialogs_are_flat) {
    const SkColor link = SkColorSetRGB(0x33, 0x67, 0xD6);
    for (const ui::ColorId id :
         {ui::kColorLinkForeground, ui::kColorLinkForegroundDefault,
          ui::kColorLinkForegroundPressed,
          ui::kColorLinkForegroundPressedDefault}) {
      mixer[id] = {link};
    }
  }

  // Chrome 66's incognito window: theme_properties.cc and
  // native_theme_dark_aura.cc.
  mixer[kColorClassicDarkWindowIcon] = {SK_ColorTRANSPARENT};
  if (key.classic_dark_incognito) {
    const SkColor field = SkColorSetRGB(0x62, 0x62, 0x62);
    const SkColor list = SkColorSetRGB(0x28, 0x28, 0x28);
    const SkColor white = SK_ColorWHITE;
    mixer[kColorClassicDarkWindowIcon] = {SkColorSetRGB(0xD6, 0xD6, 0xD6)};
    mixer[kColorLocationBarBackground] = {field};
    mixer[kColorLocationBarBackgroundHovered] = {field};
    mixer[kColorOmniboxText] = {white};
    mixer[kColorOmniboxTextDimmed] = {Blend(white, field, SkAlpha{128})};
    mixer[kColorOmniboxSelectionBackground] = {
        Blend(SkColorSetRGB(0x33, 0x67, 0xD6), field, SkAlpha{0xCC})};
    mixer[kColorOmniboxSelectionForeground] = {white};
    // Secure pages have no green there.
    mixer[kColorOmniboxSecurityChipSecure] = {white};
    mixer[kColorOmniboxSecurityChipDangerous] = {white};
    mixer[kColorBookmarkBarForeground] = {white};
    mixer[kColorInfoBarBackground] = {SkColorSetRGB(0x32, 0x32, 0x32)};
    mixer[kColorInfoBarForeground] = {white};
    mixer[kColorToolbarContentAreaSeparator] = {list};
    mixer[kColorDownloadShelfContentAreaSeparator] = {list};
    mixer[kColorOmniboxResultsBackground] = {list};
    mixer[kColorOmniboxResultsBackgroundSelected] = {
        Blend(white, list, SkAlpha{0x14})};
    mixer[kColorOmniboxResultsBackgroundHovered] = {
        Blend(white, list, SkAlpha{0x0D})};
    for (const ui::ColorId id :
         {kColorOmniboxResultsTextSelected, kColorOmniboxResultsIcon,
          kColorOmniboxResultsIconSelected}) {
      mixer[id] = {white};
    }
    for (const ui::ColorId id : {kColorOmniboxResultsTextDimmed,
                                 kColorOmniboxResultsTextDimmedSelected}) {
      mixer[id] = {Blend(white, list, SkAlpha{0x80})};
    }
    for (const ui::ColorId id :
         {kColorOmniboxResultsUrl, kColorOmniboxResultsUrlSelected}) {
      mixer[id] = {SkColorSetRGB(0x8A, 0xB4, 0xF8)};  // kGoogleBlue300
    }
  }
}
