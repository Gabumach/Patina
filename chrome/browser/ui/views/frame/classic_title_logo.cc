// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/frame/classic_title_logo.h"

#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/grit/theme_resources.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/base/theme_provider.h"
#include "ui/classic/brand.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/views/widget/widget.h"

namespace classic {

namespace {

// Chrome 4: glass_browser_frame_view.cc.
constexpr int kLogoTop = 3;         // kLogoTopSpacing
constexpr int kSpaceAfterLogo = 7;  // kLogoCaptionSpacing

const gfx::ImageSkia& Picture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

}  // namespace

TitleLogo::TitleLogo(BrowserView* browser_view) : browser_view_(browser_view) {
  // The window can be dragged there.
  SetCanProcessEventsWithinSubtree(false);
  SetVisible(false);
}

TitleLogo::~TitleLogo() = default;

int TitleLogo::GetPictureId() const {
  return GetWidget() && GetWidget()->ShouldUseNativeFrame() &&
                 !(GetThemeProvider() &&
                   GetThemeProvider()->HasCustomImage(IDR_THEME_FRAME))
             ? IDR_CLASSIC_TITLEBAR_LOGO
             : IDR_CLASSIC_TITLEBAR_LOGO_LIGHT;
}

void TitleLogo::UpdatePlace(const gfx::Rect& caption_buttons) {
  const auto* const browser =
      static_cast<const BrowserView*>(browser_view_.view());
  const gfx::Size size = Picture(GetPictureId()).size();
  // Eras without one have an empty pixel. With Aero, Windows draws the buttons:
  // `caption_buttons` is at the right place then, but has no width.
  SetVisible(size.width() > 1 && GetBrand() == Brand::kChrome &&
             caption_buttons.x() > 0 && browser && browser->GetWidget() &&
             browser->GetTabStripVisible() && !browser->IsMaximized() &&
             !browser->IsFullscreen());
  SetBoundsRect(
      gfx::Rect(gfx::Point(caption_buttons.x() - kSpaceAfterLogo - size.width(),
                           kLogoTop),
                size));
}

void TitleLogo::OnPaint(gfx::Canvas* canvas) {
  canvas->DrawImageInt(Picture(GetPictureId()), 0, 0);
}

BEGIN_METADATA(TitleLogo)
END_METADATA

}  // namespace classic
