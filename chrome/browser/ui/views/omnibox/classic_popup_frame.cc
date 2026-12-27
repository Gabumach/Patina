// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/omnibox/classic_popup_frame.h"

#include <memory>

#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/grit/theme_resources.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/compositor/layer.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/rounded_corners_f.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/views/background.h"

namespace {

// Chrome 5: BubbleBorder::GetCornerRadius()
constexpr int kCornerRadius = 4;
// Chrome 5: kGlassPopupAlpha, of 255.
constexpr float kGlassPopupAlpha = 240;

const gfx::ImageSkia& Picture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

// Chrome 5: BubbleBorder::Paint(), without the part for bubbles with an arrow.
class ClassicPopupBorder : public views::View {
  METADATA_HEADER(ClassicPopupBorder, views::View)

 public:
  ClassicPopupBorder() { SetCanProcessEventsWithinSubtree(false); }

  void OnPaint(gfx::Canvas* canvas) override {
    const gfx::ImageSkia& top_left = Picture(IDR_BUBBLE_TL);
    const gfx::ImageSkia& top = Picture(IDR_BUBBLE_T);
    const gfx::ImageSkia& top_right = Picture(IDR_BUBBLE_TR);
    const gfx::ImageSkia& right = Picture(IDR_BUBBLE_R);
    const gfx::ImageSkia& bottom_right = Picture(IDR_BUBBLE_BR);
    const gfx::ImageSkia& bottom = Picture(IDR_BUBBLE_B);
    const gfx::ImageSkia& bottom_left = Picture(IDR_BUBBLE_BL);
    const gfx::ImageSkia& left = Picture(IDR_BUBBLE_L);
    const int w = width();
    const int h = height();

    canvas->DrawImageInt(top_left, 0, 0);
    canvas->DrawImageInt(top_right, w - top_right.width(), 0);
    canvas->DrawImageInt(bottom_right, w - bottom_right.width(),
                         h - bottom_right.height());
    canvas->DrawImageInt(bottom_left, 0, h - bottom_left.height());

    canvas->TileImageInt(top, top_left.width(), 0,
                         w - top_left.width() - top_right.width(),
                         top.height());
    canvas->TileImageInt(right, w - right.width(), top_right.height(),
                         right.width(),
                         h - top_right.height() - bottom_right.height());
    canvas->TileImageInt(bottom, bottom_left.width(), h - bottom.height(),
                         w - bottom_left.width() - bottom_right.width(),
                         bottom.height());
    canvas->TileImageInt(left, 0, top_left.height(), left.width(),
                         h - top_left.height() - bottom_left.height());
  }
};

BEGIN_METADATA(ClassicPopupBorder)
END_METADATA

}  // namespace

ClassicPopupFrame::ClassicPopupFrame(views::View* contents)
    : contents_(contents) {
  // A layer is a separate picture that is put on the window at the end, which
  // is what makes rounded corners and transparency possible here.
  contents_host_ = AddChildView(std::make_unique<views::View>());
  contents_host_->SetBackground(
      views::CreateSolidBackground(kColorOmniboxResultsBackground));
  contents_host_->SetPaintToLayer();
  contents_host_->layer()->SetFillsBoundsOpaquely(false);
  contents_host_->layer()->SetRoundedCornerRadius(
      gfx::RoundedCornersF(kCornerRadius));
  contents_host_->layer()->SetIsFastRoundedCorner(true);
  contents_host_->layer()->SetOpacity(kGlassPopupAlpha / 255);
  contents_host_->AddChildViewRaw(contents);

  // Chrome 5 painted the frame over the list too, because it "looks slightly
  // better in the corners".
  border_ = AddChildView(std::make_unique<ClassicPopupBorder>());
  border_->SetPaintToLayer();
  border_->layer()->SetFillsBoundsOpaquely(false);
}

ClassicPopupFrame::~ClassicPopupFrame() = default;

// static
gfx::Insets ClassicPopupFrame::GetFrameInsets() {
  return gfx::Insets::TLBR(
      Picture(IDR_BUBBLE_T).height(), Picture(IDR_BUBBLE_L).width(),
      Picture(IDR_BUBBLE_B).height(), Picture(IDR_BUBBLE_R).width());
}

void ClassicPopupFrame::Layout(PassKey) {
  border_->SetBoundsRect(GetLocalBounds());
  gfx::Rect inside = GetLocalBounds();
  inside.Inset(GetFrameInsets());
  contents_host_->SetBoundsRect(inside);
  contents_->SetBoundsRect(contents_host_->GetLocalBounds());
}

BEGIN_METADATA(ClassicPopupFrame)
END_METADATA
