// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/bookmarks/classic_bookmark_bar_parts.h"

#include <utility>

#include "base/numerics/safe_conversions.h"
#include "cc/paint/paint_flags.h"
#include "cc/paint/paint_shader.h"
#include "chrome/browser/themes/theme_properties.h"
#include "chrome/browser/ui/classic_era/theme_pictures.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/views/bookmarks/bookmark_bar_view.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/themed_background.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "content/public/browser/web_contents.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/nine_image_painter_factory.h"
#include "ui/base/theme_provider.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/point_f.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/geometry/skia_conversions.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/scoped_canvas.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/controls/button/label_button_border.h"
#include "ui/views/controls/classic_ripple.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/link.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/painter.h"

namespace {

// Chrome 5: kPreferredPaddingVertical and kPreferredPaddingHorizontal in
// text_button.cc.
constexpr auto kTextButtonInsets = gfx::Insets::VH(5, 6);

// Chrome 5: kNewtabBarRoundness in detachable_toolbar_view.cc.
constexpr float kNewTabBarRoundness = 5;

// The separator. It fades from the edge color to the middle color, and from
// there to the toolbar's color.
constexpr SkColor kEdgeDividerColor = SkColorSetRGB(222, 234, 248);
constexpr SkColor kMiddleDividerColor = SkColorSetRGB(194, 205, 212);

}  // namespace

std::unique_ptr<views::LabelButtonBorder> CreateClassicTextButtonBorder() {
  // Nine pictures each: the corners are drawn as they are, the edges and the
  // middle are stretched to the size of the button.
  static constexpr ui::NineImageIds kHovered = {
      IDR_CLASSIC_TEXTBUTTON_TL_H, IDR_CLASSIC_TEXTBUTTON_T_H,
      IDR_CLASSIC_TEXTBUTTON_TR_H, IDR_CLASSIC_TEXTBUTTON_L_H,
      IDR_CLASSIC_TEXTBUTTON_C_H,  IDR_CLASSIC_TEXTBUTTON_R_H,
      IDR_CLASSIC_TEXTBUTTON_BL_H, IDR_CLASSIC_TEXTBUTTON_B_H,
      IDR_CLASSIC_TEXTBUTTON_BR_H};
  static constexpr ui::NineImageIds kPressed = {
      IDR_CLASSIC_TEXTBUTTON_TL_P, IDR_CLASSIC_TEXTBUTTON_T_P,
      IDR_CLASSIC_TEXTBUTTON_TR_P, IDR_CLASSIC_TEXTBUTTON_L_P,
      IDR_CLASSIC_TEXTBUTTON_C_P,  IDR_CLASSIC_TEXTBUTTON_R_P,
      IDR_CLASSIC_TEXTBUTTON_BL_P, IDR_CLASSIC_TEXTBUTTON_B_P,
      IDR_CLASSIC_TEXTBUTTON_BR_P};

  // 156 still has the class that did this, down to the fade. Nothing in Chrome
  // uses it anymore, it only needs Chrome 5's pictures.
  auto border = std::make_unique<views::LabelButtonAssetBorder>();
  // Chrome 66 has no frame there, only gray: classic_ripple.cc.
  if (classic::Numbers().has_ripples) {
    border->SetPainter(/*focused=*/false, views::Button::STATE_HOVERED,
                       nullptr);
    border->SetPainter(/*focused=*/false, views::Button::STATE_PRESSED,
                       nullptr);
  } else {
    border->SetPainter(/*focused=*/false, views::Button::STATE_HOVERED,
                       views::Painter::CreateImageGridPainter(kHovered));
    border->SetPainter(/*focused=*/false, views::Button::STATE_PRESSED,
                       views::Painter::CreateImageGridPainter(kPressed));
  }
  border->set_insets(kTextButtonInsets);
  return border;
}

void MakeClassicTextButton(views::LabelButton* button) {
  views::InstallClassicRipple(button, views::ClassicRippleKind::kBookmark,
                              kColorToolbar);
  button->SetAnimateOnStateChange(true);
}

void PaintClassicVerticalDivider(gfx::Canvas* canvas,
                                 const views::View& view,
                                 int x,
                                 int vertical_padding) {
  const int middle = view.height() / 2;

  auto paint_half = [canvas, x](int top, int bottom, SkColor from, SkColor to) {
    const SkPoint points[] = {SkPoint::Make(0, top), SkPoint::Make(0, bottom)};
    const SkColor4f colors[] = {SkColor4f::FromColor(from),
                                SkColor4f::FromColor(to)};
    cc::PaintFlags flags;
    flags.setShader(cc::PaintShader::MakeLinearGradient(points, colors, nullptr,
                                                        2, SkTileMode::kClamp));
    canvas->DrawRect(gfx::Rect(x, top, 1, bottom - top), flags);
  };
  paint_half(vertical_padding + 1, middle, kEdgeDividerColor,
             kMiddleDividerColor);
  paint_half(middle, view.height() - vertical_padding, kMiddleDividerColor,
             view.GetColorProvider()->GetColor(kColorToolbar));
}

namespace {

// The part of a theme's new tab page picture that's behind the bar. The page
// shows the rest, see classic_theme_css.cc. Chrome 5: PaintThemeBackground() in
// ntp_background_util.cc.
void PaintNewTabPagePicture(gfx::Canvas* canvas,
                            const views::View& view,
                            BrowserView* browser_view) {
  using TP = ThemeProperties;
  const ui::ThemeProvider* const theme = view.GetThemeProvider();
  if (!theme->HasCustomImage(IDR_THEME_NTP_BACKGROUND)) {
    return;
  }
  const gfx::ImageSkia& picture =
      *theme->GetImageSkiaNamed(IDR_THEME_NTP_BACKGROUND);
  const int alignment = theme->GetDisplayProperty(TP::NTP_BACKGROUND_ALIGNMENT);
  const int tiling = theme->GetDisplayProperty(TP::NTP_BACKGROUND_TILING);

  int x = 0;
  int y = 0;
  if (alignment & TP::ALIGN_BOTTOM) {
    content::WebContents* const page =
        browser_view->GetActiveWebContents();
    y = view.height() + (page ? page->GetContainerBounds().height() : 0) -
        picture.height();
  }
  if (alignment & TP::ALIGN_RIGHT) {
    x = view.width() - picture.width();
  } else if (!(alignment & TP::ALIGN_LEFT)) {
    x = view.width() / 2 - picture.width() / 2;
  }

  int width = view.width() + picture.width();
  int height = view.height() + picture.height();
  if (tiling != TP::REPEAT && tiling != TP::REPEAT_X) {
    width = picture.width();
  } else if (x > 0) {
    x = x % picture.width() - picture.width();
  }
  if (tiling != TP::REPEAT && tiling != TP::REPEAT_Y) {
    height = picture.height();
  } else if (y > 0) {
    y = y % picture.height() - picture.height();
  }
  gfx::ScopedCanvas scoped(canvas);
  canvas->ClipRect(view.GetLocalBounds());
  canvas->TileImageInt(picture, x, y, width, height);
}

}  // namespace

// ClassicBookmarkBarBackground -----------------------------------------------

ClassicBookmarkBarBackground::ClassicBookmarkBarBackground(
    BrowserView* browser_view)
    : browser_view_(browser_view) {}

ClassicBookmarkBarBackground::~ClassicBookmarkBarBackground() = default;

void ClassicBookmarkBarBackground::Paint(gfx::Canvas* canvas,
                                         views::View* view) const {
  const auto* const bar = static_cast<const BookmarkBarView*>(view);
  const ui::ColorProvider* const colors = view->GetColorProvider();
  const int width = view->width();
  const int height = view->height();
  const SkColor line_color =
      colors->GetColor(kColorToolbarContentAreaSeparator);

  if (!bar->IsDetached()) {
    // More of the toolbar's picture, starting where the toolbar's part ends,
    // and a line at the bottom.
    ThemedBackground::PaintBackground(
        canvas, view, browser_view_,
        ThemedBackground::ThemeChoice::kToolbarTheme);
    canvas->FillRect(gfx::Rect(0, height - 1, width, 1), line_color);
    return;
  }

  const double detached = bar->GetDetachedAmount();
  if (!classic::Numbers().new_tab_bar_is_box) {
    // Chrome 47 and 66: PaintDetachedBookmarkBar(). A theme's toolbar color
    // wins.
    const bool is_dark = classic::IsDarkWindow(*view);
    const ui::ThemeProvider* const theme = view->GetThemeProvider();
    const SkColor toolbar = colors->GetColor(kColorToolbar);
    const bool has_theme = theme && theme->HasCustomImage(IDR_THEME_TOOLBAR);
    const SkColor flat =
        has_theme ? toolbar
        : is_dark ? SkColorSetRGB(0x32, 0x32, 0x32)
                  : SkColor{classic::Numbers().new_tab_bar_flat_color};
    const SkColor flat_line =
        has_theme
            ? SkColorSetA(colors->GetColor(kColorBookmarkBarForeground), 0x26)
        : is_dark ? SkColorSetRGB(0x4C, 0x4C, 0x4C)
                  : SkColor{classic::Numbers().new_tab_bar_flat_line_color};
    canvas->FillRect(
        view->GetLocalBounds(),
        color_utils::AlphaBlend(flat, toolbar, static_cast<float>(detached)));
    canvas->FillRect(gfx::Rect(0, 0, width, 1), line_color);
    canvas->FillRect(gfx::Rect(0, height - 1, width, 1), flat_line);
    return;
  }

  // The page behind the box.
  canvas->FillRect(view->GetLocalBounds(),
                   colors->GetColor(kColorNewTabPageBackground));
  PaintNewTabPagePicture(canvas, *view, browser_view_);

  // The box. `detached` goes from 1 to 0 when the bar gets pinned (Ctrl+B),
  // which makes the box grow until it fills the bar.
  gfx::RectF box(view->GetLocalBounds());
  box.Inset(
      gfx::InsetsF::VH(classic::Numbers().new_tab_bar_margin_y * detached,
                       classic::Numbers().new_tab_bar_margin_x * detached));
  // Half a pixel to the side, so the line covers whole pixels.
  box.Offset(-0.5f, -0.5f);
  const float roundness = kNewTabBarRoundness * detached;

  cc::PaintFlags flags;
  flags.setAntiAlias(true);
  flags.setColor(colors->GetColor(kColorToolbar));
  canvas->DrawRoundRect(box, roundness, flags);
  // A theme's ntp_header, or the era's. Gray is what 156 has without a theme.
  SkColor outline = colors->GetColor(kColorNewTabPageHeader);
  if (outline == SkColorSetRGB(0x96, 0x96, 0x96)) {
    outline = classic::Numbers().new_tab_bar_outline_color;
  }
  flags.setColor(SkColorSetA(outline, 96));
  flags.setStyle(cc::PaintFlags::kStroke_Style);
  flags.setStrokeWidth(1);
  canvas->DrawRoundRect(box, roundness, flags);

  // The line is at the top now, under the toolbar.
  canvas->FillRect(gfx::Rect(0, 0, width, 1), line_color);
}

// ClassicBookmarkBarSeparator ------------------------------------------------

ClassicBookmarkBarSeparator::ClassicBookmarkBarSeparator() {
  // Chrome 5: kSeparatorWidth. The bar decides the height.
  SetPreferredSize(
      gfx::Size(classic::Numbers().has_short_bookmark_line ? 7 : 4, 1));
  GetViewAccessibility().SetRole(ax::mojom::Role::kSplitter);
  GetViewAccessibility().SetName(
      l10n_util::GetStringUTF8(IDS_ACCNAME_SEPARATOR));
}

ClassicBookmarkBarSeparator::~ClassicBookmarkBarSeparator() = default;

void ClassicBookmarkBarSeparator::OnPaint(gfx::Canvas* canvas) {
  if (classic::Numbers().has_short_bookmark_line) {
    // Chrome 66: a bit of the text's color, 1 px wide at any scale.
    constexpr int kHeight = 16;
    gfx::ScopedCanvas scoped_canvas(canvas);
    const float scale = canvas->UndoDeviceScaleFactor();
    canvas->FillRect(
        gfx::Rect(base::ClampRound(2 * scale),
                  base::ClampRound((height() - kHeight + 1) / 2 * scale), 1,
                  base::ClampRound(kHeight * scale)),
        SkColorSetA(GetColorProvider()->GetColor(kColorBookmarkBarForeground),
                    0x26));
    return;
  }
  PaintClassicVerticalDivider(canvas, *this, /*x=*/2,  // kSeparatorStartX
                              /*vertical_padding=*/1);
}

BEGIN_METADATA(ClassicBookmarkBarSeparator)
END_METADATA

// ClassicBookmarkBarInstructions ---------------------------------------------

ClassicBookmarkBarInstructions::ClassicBookmarkBarInstructions(
    base::RepeatingClosure import) {
  // Chrome 5: kViewPadding, between the text and the link.
  auto* const layout = SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 6));
  layout->set_cross_axis_alignment(
      views::BoxLayout::CrossAxisAlignment::kCenter);

  auto* const text = AddChildView(std::make_unique<views::Label>(
      l10n_util::GetStringUTF16(IDS_BOOKMARKS_NO_ITEMS)));
  text->SetEnabledColor(kColorBookmarkBarForeground);
  text->SetAutoColorReadabilityEnabled(false);
  text->SetHorizontalAlignment(gfx::ALIGN_LEFT);

  auto* const link = AddChildView(std::make_unique<views::Link>(
      l10n_util::GetStringUTF16(IDS_BOOKMARK_BAR_IMPORT_LINK)));
  link->SetEnabledColor(kColorBookmarkBarForeground);
  link->SetAutoColorReadabilityEnabled(false);
  link->SetForceUnderline(true);
  // "We don't want the link to alter tab navigation."
  link->SetFocusBehavior(FocusBehavior::ACCESSIBLE_ONLY);
  link->SetCallback(std::move(import));

  GetViewAccessibility().SetRole(ax::mojom::Role::kGroup);
}

ClassicBookmarkBarInstructions::~ClassicBookmarkBarInstructions() = default;

BEGIN_METADATA(ClassicBookmarkBarInstructions)
END_METADATA
