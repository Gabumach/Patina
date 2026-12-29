// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/classic_era/theme_pictures.h"

#include "cc/paint/color_filter.h"
#include "cc/paint/paint_flags.h"
#include "chrome/browser/themes/theme_properties.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/grit/theme_resources.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "third_party/skia/include/core/SkBlendMode.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/base/theme_provider.h"
#include "ui/classic/classic_era.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/image/image_skia_operations.h"
#include "ui/views/view.h"

namespace classic {

namespace {

bool IsSameTint(const color_utils::HSL& a, const color_utils::HSL& b) {
  return a.h == b.h && a.s == b.s && a.l == b.l;
}

// `picture` with what the theme paints behind it: its picture `background_id`
// or its color for buttons.
gfx::ImageSkia PaintBehind(const views::View& view,
                           const gfx::ImageSkia& picture,
                           int background_id,
                           int mask_id) {
  const ui::ThemeProvider* const theme = view.GetThemeProvider();
  if (!mask_id || !theme || !view.GetColorProvider() ||
      !Numbers().theme_paints_behind_buttons) {
    return picture;
  }

  const SkColor color =
      view.GetColorProvider()->GetColor(kColorCaptionButtonBackground);
  gfx::ImageSkia background;
  if (theme->HasCustomImage(background_id)) {
    background = *theme->GetImageSkiaNamed(background_id);
  } else if (SkColorGetA(color) != SK_AlphaTRANSPARENT) {
    SkBitmap nothing;
    nothing.allocN32Pixels(1, 1);
    nothing.eraseColor(SK_ColorTRANSPARENT);
    background = gfx::ImageSkia::CreateFrom1xBitmap(nothing);
  } else {
    return picture;
  }

  // With some themes the icons can hardly be seen on it (Hatsune Miku). They
  // couldn't in Chrome 5 either.
  // Some masks are wider than their button. Chrome 5 cut that off too.
  const gfx::ImageSkia mask = gfx::ImageSkiaOperations::ExtractSubset(
      *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(mask_id),
      gfx::Rect(picture.size()));
  return gfx::ImageSkiaOperations::CreateSuperimposedImage(
      gfx::ImageSkiaOperations::CreateButtonBackground(color, background, mask),
      picture);
}

}  // namespace

gfx::ImageSkia GetTintedPicture(const views::View& view, int id) {
  const gfx::ImageSkia& picture =
      *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
  const ui::ThemeProvider* const theme = view.GetThemeProvider();
  if (!theme) {
    return picture;  // Not in a window yet.
  }
  color_utils::HSL tint = theme->GetTint(ThemeProperties::TINT_BUTTONS);
  // Without a theme 156 still has tints of its own, for its dark toolbars.
  for (const bool dark : {false, true}) {
    if (IsSameTint(
            tint, ThemeProperties::GetDefaultTint(ThemeProperties::TINT_BUTTONS,
                                                  /*incognito=*/false, dark))) {
      return picture;
    }
  }
  color_utils::MakeHSLShiftValid(&tint);
  if (!color_utils::IsHSLShiftMeaningful(tint)) {
    return picture;
  }
  return gfx::ImageSkiaOperations::CreateHSLShiftedImage(picture, tint);
}

gfx::ImageSkia GetWindowIcon(const views::View& view, int id) {
  const gfx::ImageSkia& picture =
      *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
  const ui::ColorProvider* const colors = view.GetColorProvider();
  const SkColor color = colors ? colors->GetColor(kColorClassicDarkWindowIcon)
                               : SK_ColorTRANSPARENT;
  return SkColorGetA(color) == SK_AlphaTRANSPARENT
             ? picture
             : gfx::ImageSkiaOperations::CreateColorMask(picture, color);
}

bool IsDarkWindow(const views::View& view) {
  const ui::ColorProvider* const colors = view.GetColorProvider();
  return colors && SkColorGetA(colors->GetColor(kColorClassicDarkWindowIcon)) !=
                       SK_AlphaTRANSPARENT;
}

bool GetDarkWindowFlags(const views::View& view, cc::PaintFlags* flags) {
  if (!IsDarkWindow(view)) {
    return false;
  }
  flags->setColorFilter(cc::ColorFilter::MakeBlend(
      SkColor4f::FromColor(
          view.GetColorProvider()->GetColor(kColorLocationBarBackground)),
      SkBlendMode::kModulate));
  return true;
}

gfx::ImageSkia GetToolbarButtonPicture(const views::View& view,
                                       int id,
                                       int mask_id) {
  if (view.GetColorProvider() &&
      SkColorGetA(view.GetColorProvider()->GetColor(
          kColorClassicDarkWindowIcon)) != SK_AlphaTRANSPARENT) {
    return GetWindowIcon(view, id);
  }
  if (mask_id == IDR_CLASSIC_STAR_MASK && Numbers().star_inside_address_bar) {
    // Chrome 25: the star isn't a toolbar button anymore.
    return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
  }
  return PaintBehind(view, GetTintedPicture(view, id),
                     IDR_THEME_BUTTON_BACKGROUND, mask_id);
}

gfx::ImageSkia GetNewTabButtonPicture(const views::View& view, int id) {
  return PaintBehind(
      view, *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id),
      IDR_THEME_WINDOW_CONTROL_BACKGROUND, IDR_NEWTAB_BUTTON_MASK);
}

}  // namespace classic
