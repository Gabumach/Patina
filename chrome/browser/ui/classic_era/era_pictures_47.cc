// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/classic_era/era_pictures_47.h"

#include "chrome/browser/ui/classic_era/era_pictures_66.h"
#include "chrome/grit/browser_resources.h"
#include "chrome/grit/theme_resources.h"
#include "ui/resources/grit/ui_resources.h"

namespace classic {

namespace {

struct Replacement {
  int id;
  int era_id;
};

// The files are in chrome/app/theme/default_100_percent/classic/47/. They're
// Chromium 47's own, only the tab's close button is drawn from its shape there.
constexpr Replacement kPictures[] = {
    {IDR_CLASSIC_BUBBLE_ARROW_BOTTOM, IDR_ERA47_BUBBLE_ARROW_BOTTOM},
    {IDR_CLASSIC_BUBBLE_ARROW_LEFT, IDR_ERA47_BUBBLE_ARROW_LEFT},
    {IDR_CLASSIC_BUBBLE_ARROW_RIGHT, IDR_ERA47_BUBBLE_ARROW_RIGHT},
    {IDR_CLASSIC_BUBBLE_ARROW_TOP, IDR_ERA47_BUBBLE_ARROW_TOP},
    {IDR_CLASSIC_HISTORY, IDR_ERA47_HISTORY},
    {IDR_TAB_CLOSE, IDR_ERA47_TAB_CLOSE},
    {IDR_TAB_CLOSE_H, IDR_ERA47_TAB_CLOSE_H},
    {IDR_TAB_CLOSE_P, IDR_ERA47_TAB_CLOSE_P},
    {IDR_TAB_CLOSE_MASK, IDR_ERA47_TAB_CLOSE_MASK},
    {IDR_FINDINPAGE_CLOSE, IDR_ERA47_TAB_CLOSE},
    {IDR_FINDINPAGE_CLOSE_H, IDR_ERA47_TAB_CLOSE_H},
    {IDR_FINDINPAGE_CLOSE_P, IDR_ERA47_TAB_CLOSE_P},
    {IDR_FINDINPAGE_CLOSE_MASK, IDR_ERA47_TAB_CLOSE_MASK},
    {IDR_ERA25_OMNIBOX_BORDER, IDR_ERA47_OMNIBOX_BORDER},
    {IDR_CLASSIC_BOOKMARK_BAR_CHEVRONS, IDR_ERA47_CHEVRON},
    {IDR_BOOKMARK_BAR_APPS_SHORTCUT, IDR_ERA47_APPS_SHORTCUT},
    {IDR_CLASSIC_EXTENSIONS_CHEVRON, IDR_ERA47_EXTENSIONS_CHEVRON},
    {IDR_CLASSIC_EXTENSIONS_CHEVRON_H, IDR_ERA47_EXTENSIONS_CHEVRON_H},
    {IDR_CLASSIC_EXTENSIONS_CHEVRON_P, IDR_ERA47_EXTENSIONS_CHEVRON_P},
    {IDR_CLASSIC_SAD_FAVICON, IDR_ERA47_SAD_FAVICON},
    {IDR_DOWNLOADS_FAVICON, IDR_ERA47_DOWNLOADS_FAVICON},
    {IDR_PLUGINS_FAVICON, IDR_ERA47_PLUGINS_FAVICON},
    {IDR_CLASSIC_BLOCKED_SCRIPT, IDR_ERA47_BLOCKED_SCRIPT},
    {IDR_INFOBAR_GEOLOCATION, IDR_ERA47_INFOBAR_GEOLOCATION},
    {IDR_INFOBAR_NOTIFICATION, IDR_ERA47_INFOBAR_NOTIFICATION},
    {IDR_CLASSIC_ZOOM_MINUS, IDR_ERA47_ZOOM_MINUS},
    {IDR_CLASSIC_ZOOM_PLUS, IDR_ERA47_ZOOM_PLUS},
    {IDR_CLASSIC_DEFAULT_FAVICON, IDR_ERA47_DEFAULT_FAVICON},
    // Not a picture, but swapped the same way.
    {IDR_CLASSIC_INCOGNITO_TAB_HTML, IDR_ERA47_INCOGNITO_TAB_HTML},
};

}  // namespace

void AddPictures47(EraData& era) {
  // Its bubbles already looked like Chrome 66's.
  AddBubblePictures66(era);
  for (const auto& [id, era_id] : kPictures) {
    era.pictures[id] = era_id;
  }
}

}  // namespace classic
