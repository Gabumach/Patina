// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/classic_constrained_frame.h"

#include <algorithm>

#include "base/functional/bind.h"
#include "chrome/grit/theme_resources.h"
#include "third_party/skia/include/core/SkPath.h"
#include "ui/base/hit_test.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/look.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/scoped_canvas.h"
#include "ui/strings/grit/ui_strings.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/resources/grit/views_resources.h"
#include "ui/views/widget/widget.h"
#include "ui/views/window/client_view.h"
#include "ui/views/window/frame_background.h"
#include "ui/views/window/window_shape.h"

namespace {

constexpr int kFrameBorder = 4;
constexpr int kFrameShadow = 1;
constexpr int kClientEdge = 1;
// The frame and the edge around the contents.
constexpr int kBorder = kFrameBorder + kClientEdge;
// A border and an icon of 16 px, although it has none, and 3 px below.
constexpr int kTopBorder = kFrameBorder + 16 + 3;

constexpr SkColor kFrameColor = SkColorSetRGB(66, 116, 201);
constexpr SkColor kContentsShadow = SkColorSetARGB(51, 0, 0, 0);
constexpr SkColor kClientEdgeColor = SkColorSetRGB(210, 225, 246);

const gfx::ImageSkia* GetPicture(int id) {
  return ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

}  // namespace

ClassicConstrainedFrame::ClassicConstrainedFrame()
    : frame_background_(std::make_unique<views::FrameBackground>()) {
  close_button_ =
      AddChildView(std::make_unique<views::ImageButton>(base::BindRepeating(
          [](views::View* frame) { frame->GetWidget()->Close(); },
          base::Unretained(this))));
  close_button_->SetImageModel(
      views::Button::STATE_NORMAL,
      ui::ImageModel::FromResourceId(IDR_CLASSIC_CLOSE_SA));
  close_button_->SetImageModel(
      views::Button::STATE_HOVERED,
      ui::ImageModel::FromResourceId(IDR_CLASSIC_CLOSE_SA_H));
  close_button_->SetImageModel(
      views::Button::STATE_PRESSED,
      ui::ImageModel::FromResourceId(IDR_CLASSIC_CLOSE_SA_P));
  close_button_->GetViewAccessibility().SetName(
      l10n_util::GetStringUTF16(IDS_APP_CLOSE));
  close_button_->SetFocusBehavior(FocusBehavior::NEVER);
}

ClassicConstrainedFrame::~ClassicConstrainedFrame() = default;

gfx::Rect ClassicConstrainedFrame::GetBoundsForClientView() const {
  return gfx::Rect(kBorder, kTopBorder, std::max(0, width() - 2 * kBorder),
                   std::max(0, height() - kTopBorder - kBorder));
}

gfx::Rect ClassicConstrainedFrame::GetWindowBoundsForClientBounds(
    const gfx::Rect& client_bounds) const {
  return gfx::Rect(client_bounds.x() - kBorder, client_bounds.y() - kTopBorder,
                   client_bounds.width() + 2 * kBorder,
                   client_bounds.height() + kTopBorder + kBorder);
}

int ClassicConstrainedFrame::NonClientHitTest(const gfx::Point& point) {
  // It can't be moved or resized.
  return bounds().Contains(point) ? HTCLIENT : HTNOWHERE;
}

gfx::Size ClassicConstrainedFrame::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  return GetWindowBoundsForClientBounds(
             gfx::Rect(GetWidget()->client_view()->GetPreferredSize({})))
      .size();
}

void ClassicConstrainedFrame::Layout(PassKey) {
  const gfx::Size size = close_button_->GetPreferredSize({});
  close_button_->SetBounds(width() - kFrameBorder - size.width(), kFrameShadow,
                           size.width(), size.height());
  LayoutSuperclass<views::FrameView>(this);
}

void ClassicConstrainedFrame::OnPaint(gfx::Canvas* canvas) {
  gfx::ScopedCanvas scoped_canvas(canvas);
  SkPath shape;
  views::GetDefaultWindowMask(size(), &shape);
  canvas->ClipPath(shape, /*do_anti_alias=*/false);

  const gfx::ImageSkia* const theme_frame = GetPicture(IDR_THEME_FRAME);
  frame_background_->set_frame_color(kFrameColor);
  frame_background_->set_theme_image(*theme_frame);
  frame_background_->set_top_area_height(theme_frame->height());
  if (classic::GetWindowFrame() == classic::WindowFrame::kBlue) {
    // As on Windows XP.
    frame_background_->SetCornerImages(
        GetPicture(IDR_WINDOW_TOP_LEFT_CORNER),
        GetPicture(IDR_WINDOW_TOP_RIGHT_CORNER),
        GetPicture(IDR_WINDOW_BOTTOM_LEFT_CORNER),
        GetPicture(IDR_WINDOW_BOTTOM_RIGHT_CORNER));
    frame_background_->SetSideImages(GetPicture(IDR_WINDOW_LEFT_SIDE),
                                     GetPicture(IDR_WINDOW_TOP_CENTER),
                                     GetPicture(IDR_WINDOW_RIGHT_SIDE),
                                     GetPicture(IDR_WINDOW_BOTTOM_CENTER));
  } else {
    frame_background_->SetCornerImages(
        GetPicture(IDR_CLASSIC_CONSTRAINED_TOP_LEFT_CORNER),
        GetPicture(IDR_CLASSIC_CONSTRAINED_TOP_RIGHT_CORNER),
        GetPicture(IDR_CLASSIC_CONSTRAINED_BOTTOM_LEFT_CORNER),
        GetPicture(IDR_CLASSIC_CONSTRAINED_BOTTOM_RIGHT_CORNER));
    frame_background_->SetSideImages(
        GetPicture(IDR_CLASSIC_CONSTRAINED_LEFT_SIDE),
        GetPicture(IDR_CLASSIC_CONSTRAINED_TOP_CENTER),
        GetPicture(IDR_CLASSIC_CONSTRAINED_RIGHT_SIDE),
        GetPicture(IDR_CLASSIC_CONSTRAINED_BOTTOM_CENTER));
  }
  frame_background_->PaintRestored(canvas, this);

  gfx::Rect edge = GetBoundsForClientView();
  edge.Outset(kClientEdge);
  gfx::Rect shadow = edge;
  shadow.Outset(kFrameShadow);
  canvas->FillRect(shadow, kContentsShadow);
  canvas->FillRect(edge, kClientEdgeColor);
}

BEGIN_METADATA(ClassicConstrainedFrame)
END_METADATA
