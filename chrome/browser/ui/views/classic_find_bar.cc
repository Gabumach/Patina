// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The look of Chrome 5's find bar (its find_bar_view.cc). What the find bar does
// is still in 156's find_bar_view.cc.

#include <algorithm>
#include <memory>

#include "cc/paint/paint_flags.h"
#include "chrome/browser/ui/classic_era/theme_pictures.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/views/find_bar_host.h"
#include "chrome/browser/ui/views/find_bar_owner.h"
#include "chrome/browser/ui/views/find_bar_view.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/themed_background.h"
#include "chrome/browser/ui/views/toolbar/toolbar_view.h"
#include "chrome/grit/theme_resources.h"
#include "third_party/skia/include/core/SkBlendMode.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/models/image_model.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/base/theme_provider.h"
#include "ui/classic/classic_era.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/image/image_skia_operations.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/animation/ink_drop_host.h"
#include "ui/views/border.h"
#include "ui/views/bubble/bubble_border.h"
#include "ui/views/bubble/classic_bubble_border.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/classic_ripple.h"
#include "ui/views/controls/focus_ring.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/separator.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/layout/box_layout_view.h"
#include "ui/views/vector_icons.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget.h"

namespace {

// From Chrome 5's find_bar_view.cc, with its names.
constexpr int kWhiteSpaceAfterMatchCountLabel = 1;
constexpr int kMarginRightOfCloseButton = 7;
constexpr int kMarginLeftOfFindTextfield = 12;
constexpr SkColor kBackgroundColorNoMatch = SkColorSetRGB(255, 102, 102);
// The space left and right of the text in the text box.
constexpr int kTextMargin = 3;
// While the bar slides out, its top rows are drawn at the toolbar's edge.
constexpr int kAnimatingEdgeHeight = 5;

// Chrome 66's box, without the shadow and the line around it.
constexpr int kBoxLineHeight = 28;
constexpr int kBoxMargin = 15;
constexpr int kBoxGap = 8;

const gfx::ImageSkia& Picture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

void SetPictures(views::ImageButton* button,
                 const gfx::ImageSkia& normal,
                 int hovered,
                 int pressed) {
  button->SetImageModel(views::Button::STATE_NORMAL,
                        ui::ImageModel::FromImageSkia(normal));
  button->SetImageModel(
      views::Button::STATE_HOVERED,
      ui::ImageModel::FromImageSkia(classic::GetWindowIcon(*button, hovered)));
  button->SetImageModel(
      views::Button::STATE_PRESSED,
      ui::ImageModel::FromImageSkia(classic::GetWindowIcon(*button, pressed)));
  // Chrome 47 and newer: gray while there's nothing to find.
  button->SetImageModel(
      views::Button::STATE_DISABLED,
      ui::ImageModel::FromImageSkia(
          gfx::ImageSkiaOperations::CreateTransparentImage(normal, 0.5f)));
  button->SetBorder(nullptr);
  // Not 156's round shadow under the mouse.
  views::InstallClassicRipple(button, views::ClassicRippleKind::kAroundIcon,
                              ui::kColorTextfieldBackground);
}

}  // namespace

void FindBarView::ApplyClassicStyle() {
  SetBorder(nullptr);
  SetBackground(nullptr);

  auto* const row = views::AsViewClass<views::BoxLayoutView>(find_text_->parent());
  row->SetInsideBorderInsets(gfx::Insets());
  const bool is_box = classic::Numbers().find_bar_is_box;
  if (is_box) {
    auto border = std::make_unique<views::ClassicBubbleBorder>(
        views::BubbleBorder::NONE);
    border->set_background_color(ui::kColorTextfieldBackground);
    SetBackground(std::make_unique<views::BubbleBackground>(border.get()));
    SetBorder(std::move(border));
    separator_->SetPreferredLength(kBoxLineHeight);
  }
  separator_->SetVisible(is_box);
  SetMainAxisAlignment(is_box ? views::BoxLayout::MainAxisAlignment::kCenter
                              : views::BoxLayout::MainAxisAlignment::kStart);
  row->SetCrossAxisAlignment(views::BoxLayout::CrossAxisAlignment::kCenter);

  // From left to right.
  const auto set_margins = [](views::View* view, int left, int right) {
    view->SetProperty(views::kMarginsKey,
                      gfx::Insets::TLBR(0, left, 0, right));
  };
  if (is_box) {
    set_margins(find_text_, kBoxMargin - kTextMargin, kBoxGap - kTextMargin);
    set_margins(match_count_label(), kBoxGap, kBoxGap);
    set_margins(separator_, kBoxGap, kBoxGap);
    // The pictures of the arrows have more space around them.
    set_margins(find_previous_button_, 2, 2);
    set_margins(find_next_button_, 2, 2);
    set_margins(close_button_, kBoxGap, kBoxMargin + 1);
  } else {
    set_margins(find_text_, kMarginLeftOfFindTextfield, 0);
    set_margins(match_count_label(), 0, kWhiteSpaceAfterMatchCountLabel);
    set_margins(find_previous_button_, 0, 0);
    set_margins(find_next_button_, 0, 0);
    set_margins(close_button_, classic::Numbers().find_bar_button_gap,
                kMarginRightOfCloseButton);
  }

  // The text box is a picture behind the text, see OnPaint().
  // Everything is in the middle, so 2 px at the top move the text 1 px down.
  find_text_->SetBorder(views::CreateEmptyBorder(
      gfx::Insets::TLBR(2, kTextMargin, 0, kTextMargin)));
  find_text_->SetBackgroundColor(SK_ColorTRANSPARENT);
  find_text_->SetFontList(ui::ResourceBundle::GetSharedInstance().GetFontList(
      ui::ResourceBundle::BaseFont));
  find_text_->RemoveHoverEffect();
  views::FocusRing::Remove(find_text_);

  match_count_label()->SetFontList(find_text_->GetFontList());
  match_count_label()->SetBackgroundColor(SK_ColorTRANSPARENT);
  match_count_label()->SetAutoColorReadabilityEnabled(false);
  UpdateClassicPictures();
}

// Here because an era's files can change while the browser runs.
void FindBarView::UpdateClassicPictures() {
  match_count_label()->SetBorder(views::CreateEmptyBorder(gfx::Insets::TLBR(
      2 * classic::Numbers().find_bar_count_offset, 0, 0, 0)));
  UpdateMatchCountAppearance(classic_no_match_);

  SetPictures(find_previous_button_,
              classic::GetWindowIcon(*this, IDR_FINDINPAGE_PREV),
              IDR_FINDINPAGE_PREV_H, IDR_FINDINPAGE_PREV_P);
  SetPictures(find_next_button_,
              classic::GetWindowIcon(*this, IDR_FINDINPAGE_NEXT),
              IDR_FINDINPAGE_NEXT_H, IDR_FINDINPAGE_NEXT_P);
  // The same trick as the tabs' close button: a black x, and the picture on it.
  SetPictures(close_button_,
              gfx::ImageSkiaOperations::CreateSuperimposedImage(
                  gfx::ImageSkiaOperations::CreateButtonBackground(
                      SK_ColorBLACK, Picture(IDR_FINDINPAGE_CLOSE),
                      Picture(IDR_FINDINPAGE_CLOSE_MASK)),
                  Picture(IDR_FINDINPAGE_CLOSE)),
              IDR_FINDINPAGE_CLOSE_H, IDR_FINDINPAGE_CLOSE_P);
  if (classic::Numbers().find_bar_is_box) {
    // Chrome 66: larger than the tabs' x.
    constexpr int kCloseSize = 16;
    const ui::ImageModel close = ui::ImageModel::FromVectorIcon(
        views::kIcCloseOldIcon, SkColorSetRGB(0x5A, 0x5A, 0x5A), kCloseSize);
    for (auto state : {views::Button::STATE_NORMAL, views::Button::STATE_HOVERED,
                       views::Button::STATE_PRESSED}) {
      close_button_->SetImageModel(state, close);
    }
  }
}

void FindBarView::OnThemeChanged() {
  views::BoxLayoutView::OnThemeChanged();
  // Here because the look can change while the browser runs.
  ApplyClassicStyle();
  // The text box has just set its text to 156's color.
  find_text_->SetColor(GetColorProvider()->GetColor(kColorOmniboxText));
}

gfx::Size FindBarView::GetClassicPreferredSize() const {
  if (classic::Numbers().find_bar_is_box) {
    gfx::Size size(classic::Numbers().find_bar_box_width,
                   classic::Numbers().find_bar_box_height);
    size.Enlarge(GetInsets().width(), GetInsets().height());
    return size;
  }
  return gfx::Size(
      kMarginLeftOfFindTextfield + classic::Numbers().find_bar_text_width +
          Picture(IDR_FINDINPAGE_PREV).width() +
          Picture(IDR_FINDINPAGE_NEXT).width() +
          classic::Numbers().find_bar_button_gap +
          Picture(IDR_FINDINPAGE_CLOSE).width() + kMarginRightOfCloseButton,
      Picture(IDR_FIND_DIALOG_MIDDLE).height());
}

gfx::Rect FindBarView::GetClassicMatchCountBounds() const {
  // Inside the text box's border. The text box is as high as the buttons, but
  // it isn't in the middle of the find bar.
  constexpr int kSpace = 3;
  gfx::Rect bounds = ConvertRectToTarget(match_count_label()->parent(), this,
                                         match_count_label()->bounds());
  const gfx::Rect button = ConvertRectToTarget(
      find_previous_button_->parent(), this, find_previous_button_->bounds());
  bounds.set_y(button.y() + kSpace);
  bounds.set_height(button.height() - 2 * kSpace);
  return bounds;
}

void FindBarView::OnPaint(gfx::Canvas* canvas) {
  if (classic::Numbers().find_bar_is_box) {
    views::View::OnPaint(canvas);
    return;
  }
  const gfx::ImageSkia& left = Picture(IDR_FIND_DIALOG_LEFT);
  const gfx::ImageSkia& middle = Picture(IDR_FIND_DIALOG_MIDDLE);
  const gfx::ImageSkia& right = Picture(IDR_FIND_DIALOG_RIGHT);

  const auto paint_bar = [&]() {
    // The toolbar's picture goes on in the find bar. Everything in this layer
    // is cut to the bar's shape at the end.
    canvas->SaveLayerAlpha(0xFF);
    canvas->DrawColor(GetColorProvider()->GetColor(kColorToolbar));
    BrowserView* const browser_view =
        find_bar_host_ ? BrowserView::GetBrowserViewForNativeWindow(
                             find_bar_host_->find_bar_owner()
                                 ->GetOwnerWidget()
                                 ->GetNativeWindow())
                       : nullptr;
    if (browser_view && browser_view->toolbar()) {
      const views::View* const toolbar = browser_view->toolbar();
      const gfx::Point origin =
          ThemedBackground::GetClassicToolbarImageOrigin(toolbar, browser_view);
      const gfx::Vector2d from_toolbar =
          GetBoundsInScreen().origin() - toolbar->GetBoundsInScreen().origin();
      canvas->TileImageInt(
          *browser_view->GetThemeProvider()->GetImageSkiaNamed(
              IDR_THEME_TOOLBAR),
          origin.x() + from_toolbar.x(), origin.y() + from_toolbar.y() - y(), 0,
          0, width(), height());
    }
    cc::PaintFlags cut;
    cut.setBlendMode(SkBlendMode::kDstIn);
    const gfx::ImageSkia& left_shape = Picture(IDR_FIND_DLG_LEFT_BACKGROUND);
    const gfx::ImageSkia& right_shape = Picture(IDR_FIND_DLG_RIGHT_BACKGROUND);
    canvas->DrawImageInt(left_shape, 0, 0, left_shape.width(),
                         left_shape.height(), 0, 0, left_shape.width(),
                         height(), false, cut);
    canvas->DrawImageInt(right_shape, 0, 0, right_shape.width(),
                         right_shape.height(), width() - right_shape.width(), 0,
                         right_shape.width(), height(), false, cut);
    canvas->Restore();

    // The border.
    canvas->DrawImageInt(left, 0, 0);
    canvas->TileImageInt(middle, left.width(), 0,
                         width() - left.width() - right.width(),
                         middle.height());
    canvas->DrawImageInt(right, width() - right.width(), 0);
  };
  cc::PaintFlags dark;
  const bool is_dark = classic::GetDarkWindowFlags(*this, &dark);
  if (is_dark) {
    canvas->SaveLayerWithFlags(dark);
  }
  paint_bar();

  // The text box, which goes up to the first button.
  const gfx::Rect text = ConvertRectToTarget(find_text_->parent(), this,
                                             find_text_->bounds());
  const gfx::Rect button = ConvertRectToTarget(
      find_previous_button_->parent(), this, find_previous_button_->bounds());
  const gfx::ImageSkia& box_left = Picture(IDR_FIND_BOX_BACKGROUND_LEFT);
  const gfx::ImageSkia& box = Picture(IDR_FIND_BOX_BACKGROUND);
  canvas->DrawImageInt(box_left, text.x() - box_left.width(), button.y());
  // The picture once at the end, which can have a line there, and its first
  // column in front of that.
  const int box_x = std::max(text.x(), button.x() - box.width());
  canvas->DrawImageInt(box, 0, 0, 1, box.height(), text.x(), button.y(),
                       box_x - text.x(), box.height(), /*filter=*/false);
  canvas->DrawImageInt(box, box_x, button.y());
  if (is_dark) {
    canvas->Restore();
  }
  if (classic_no_match_) {
    canvas->FillRect(GetClassicMatchCountBounds(), kBackgroundColorNoMatch);
  }

  // While it slides out from under the toolbar, y() is negative. Its curved top
  // corners stay at the toolbar's edge.
  if (y() < 0) {
    canvas->Save();
    canvas->Translate(gfx::Vector2d(0, -y()));
    canvas->ClipRect(gfx::Rect(0, 0, width(), kAnimatingEdgeHeight));
    paint_bar();
    canvas->Restore();
  }
}
