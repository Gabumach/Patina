// Copyright 2017 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/tabs/new_tab_button.h"

#include <memory>

#include "base/feature_list.h"
#include "chrome/browser/ui/browser_element_identifiers.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/classic_era/theme_pictures.h"
#include "chrome/browser/ui/ui_features.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/glass_frame_service.h"
#include "chrome/browser/ui/views/frame/themed_background.h"
#include "chrome/browser/ui/views/tabs/shared/new_tab_button_menu_model.h"
#include "chrome/browser/ui/views/tabs/tab_strip.h"
#include "chrome/grit/theme_resources.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/base/theme_provider.h"
#include "ui/classic/classic_era.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/image/image_skia_operations.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/background.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/widget/widget.h"

NewTabButton::NewTabButton(PressedCallback callback,
                           const gfx::VectorIcon& icon,
                           Edge fixed_flat_edge,
                           Edge animated_flat_edge,
                           BrowserWindowInterface* browser)
    : TabStripControlButton(browser,
                            std::move(callback),
                            icon,
                            fixed_flat_edge,
                            animated_flat_edge),
      browser_(browser) {
  set_context_menu_controller(this);
  SetProperty(views::kElementIdentifierKey, kNewTabButtonElementId);
  views::InkDrop::Get(this)->SetMode(views::InkDropHost::InkDropMode::OFF);
}

NewTabButton::~NewTabButton() = default;

void NewTabButton::ShowContextMenuForViewImpl(
    View* source,
    const gfx::Point& point,
    ui::mojom::MenuSourceType source_type) {
  if (base::FeatureList::IsEnabled(features::kNewTabButtonContextMenu)) {
    context_menu_model_ = std::make_unique<NewTabButtonMenuModel>(browser_);

    int32_t menu_runner_flags =
        views::MenuRunner::HAS_MNEMONICS | views::MenuRunner::CONTEXT_MENU;

    context_menu_runner_ = std::make_unique<views::MenuRunner>(
        context_menu_model_.get(), menu_runner_flags);

    context_menu_runner_->RunMenuAt(
        source->GetWidget(), nullptr, gfx::Rect(point, gfx::Size()),
        views::MenuAnchorPosition::kTopLeft, source_type);
  }
}

void NewTabButton::UpdateBackground() {
  SetBackground(views::CreateSolidBackground(SK_ColorTRANSPARENT));
  return;
  /*   auto* const glass_frame_service = GlassFrameService::GetInstance();
    if (glass_frame_service &&
        glass_frame_service->IsBrowserWindowEligible(browser_)) {
      SetBackground(views::CreateSolidBackground(SK_ColorTRANSPARENT));
      return;
    } */
  // TabStripControlButton::UpdateBackground();
}
void NewTabButton::UpdateIcon() {
  // Chrome 5: a complete picture for each state.
  // Chrome 25: the picture is only the edge, a little see-through, and there's
  // no other one for hover. OnPaintBackground() draws the inside.
  const bool filled = classic::Numbers().has_filled_new_tab_button;
  BrowserView* const browser_view =
      browser_ ? BrowserView::GetBrowserViewForBrowser(browser_) : nullptr;
  const bool glass = GetWidget() && browser_view &&
                     ThemedBackground::IsClassicGlass(this, browser_view);
  auto set_picture = [&](ButtonState state, int id) {
    gfx::ImageSkia picture =
        filled ? *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id)
               : classic::GetNewTabButtonPicture(*this, id);
    if (filled && !classic::Numbers().has_drawn_tabs) {
      // kNativeFrameOverlayAlpha and kOpaqueFrameOverlayAlpha.
      picture = gfx::ImageSkiaOperations::CreateTransparentImage(
          picture, (glass ? 178 : 230) / 255.0);
    }
    SetImageModel(state, ui::ImageModel::FromImageSkia(picture));
  };
  set_picture(STATE_NORMAL, IDR_NEWTAB_BUTTON);
  set_picture(STATE_HOVERED, filled ? IDR_NEWTAB_BUTTON : IDR_NEWTAB_BUTTON_H);
  set_picture(STATE_PRESSED, IDR_NEWTAB_BUTTON_P);
}

// Chrome 25: NewTabButton::GetBackgroundImage(). The picture that background
// tabs have, cut to the button's shape.
void NewTabButton::OnPaintBackground(gfx::Canvas* canvas) {
  TabStripControlButton::OnPaintBackground(canvas);
  BrowserView* const browser_view =
      browser_ ? BrowserView::GetBrowserViewForBrowser(browser_) : nullptr;
  if (!classic::Numbers().has_filled_new_tab_button || !browser_view) {
    return;
  }

  const ui::ThemeProvider* const tp = GetThemeProvider();
  const gfx::ImageSkia& mask = *tp->GetImageSkiaNamed(IDR_NEWTAB_BUTTON_MASK);
  const gfx::Point origin =
      ThemedBackground::GetClassicFrameImageOrigin(this, browser_view);
  const gfx::ImageSkia tile = gfx::ImageSkiaOperations::CreateTiledImage(
      *tp->GetImageSkiaNamed(
          ThemedBackground::GetClassicBackgroundTabImageId(this, browser_view)),
      origin.x(), origin.y(), mask.width(), mask.height());

  int opacity = ThemedBackground::IsClassicGlass(this, browser_view)
                    ? classic::Numbers().glass_tab_opacity
                    : 255;
  if (GetState() == STATE_PRESSED) {
    opacity = 145;
  }
  canvas->SaveLayerAlpha(static_cast<uint8_t>(opacity));
  canvas->DrawImageInt(gfx::ImageSkiaOperations::CreateMaskedImage(tile, mask),
                       0, 0);
  canvas->Restore();
  if (GetState() == STATE_HOVERED) {
    // A bit of white over it.
    canvas->DrawImageInt(
        gfx::ImageSkiaOperations::CreateTransparentImage(
            gfx::ImageSkiaOperations::CreateColorMask(mask, SK_ColorWHITE),
            64 / 255.0),
        0, 0);
  }
}

gfx::Size NewTabButton::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  // As big as its picture.
  return ui::ResourceBundle::GetSharedInstance()
      .GetImageSkiaNamed(IDR_NEWTAB_BUTTON)
      ->size();
}
