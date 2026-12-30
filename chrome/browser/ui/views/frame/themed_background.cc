// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/frame/themed_background.h"

#include <algorithm>
#include <optional>

#include "base/numerics/safe_conversions.h"
#include "build/build_config.h"
#include "chrome/browser/themes/theme_properties.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/browser_widget.h"
#include "chrome/browser/ui/views/frame/opaque_browser_frame_view.h"
#include "chrome/browser/ui/views/frame/tab_strip_region_view.h"
#include "chrome/browser/ui/views/frame/top_container_view.h"
#include "chrome/browser/ui/views/tabs/tab_strip.h"
#include "chrome/browser/ui/views/toolbar/toolbar_view.h"
#include "chrome/grit/theme_resources.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/base/theme_provider.h"
#include "ui/classic/classic_era.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/scoped_canvas.h"
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget.h"

#if BUILDFLAG(IS_WIN)
#include "chrome/browser/win/titlebar_config.h"
#endif

namespace {

// The pictures along the toolbar's top edge (IDR_CONTENT_TOP_*): the rows that
// are above the toolbar, and the columns of the corners that are beside it.
constexpr int kShadowRows = 2;
constexpr int kCornerOutside = 3;

// From the left end of the toolbar to the incognito spy.
constexpr int kAvatarLeftSpace = 2;

bool WillPaintCustomImage(const views::View* view, int id) {
  // Chrome 5 always painted the toolbar picture, theme or not (156 only did
  // when a theme supplied one). IDR_THEME_TOOLBAR is Chrome 5's
  // theme_toolbar_default.png when no theme is installed.
  if (id == IDR_THEME_TOOLBAR) {
    return true;
  }
  const ui::ThemeProvider* const theme_provider = view->GetThemeProvider();
  return theme_provider->HasCustomImage(id);
}

bool IsFrameActive(const views::View* view) {
  return view->GetWidget() ? view->GetWidget()->ShouldPaintAsActive() : true;
}

std::pair<int, ui::ColorId> GetThemeChoiceInfo(
    ThemedBackground::ThemeChoice theme_choice,
    const views::View* view) {
  switch (theme_choice) {
    case ThemedBackground::ThemeChoice::kToolbarTheme:
      return {IDR_THEME_TOOLBAR, kColorToolbar};
    case ThemedBackground::ThemeChoice::kFrameTheme:
      if (IsFrameActive(view)) {
        return {IDR_THEME_FRAME, ui::kColorFrameActive};
      } else {
        return {IDR_THEME_FRAME_INACTIVE, ui::kColorFrameInactive};
      }
    default:
      NOTREACHED();
  }
}

}  // namespace

ThemedBackground::ThemedBackground(BrowserView* browser_view,
                                   ThemeChoice theme_choice)
    : browser_view_(browser_view), theme_choice_(theme_choice) {}

void ThemedBackground::Paint(gfx::Canvas* canvas, views::View* view) const {
  PaintBackground(canvas, view, browser_view_, theme_choice_);
}

bool ThemedBackground::PaintThemeCustomImage(gfx::Canvas* canvas,
                                             const views::View* view,
                                             const BrowserView* browser_view,
                                             ThemeChoice theme_choice) {
  int theme_resource_id = GetThemeChoiceInfo(theme_choice, view).first;

  if (!WillPaintCustomImage(view, theme_resource_id)) {
    return false;
  }

  const ui::ThemeProvider* const theme_provider = view->GetThemeProvider();
  if (theme_choice == ThemeChoice::kToolbarTheme) {
    // Chrome 5's alignment, the same one the selected tab uses
    // (HorizontalTabStyleViews::PaintClassicTab()).
    const gfx::Point origin = GetClassicToolbarImageOrigin(view, browser_view);
    canvas->TileImageInt(*theme_provider->GetImageSkiaNamed(theme_resource_id),
                         origin.x(), origin.y(), 0, 0, view->width(),
                         view->height());
    if (browser_view && view == browser_view->toolbar()) {
      PaintClassicToolbarShine(canvas, view, browser_view);
    }
    return true;
  }
  PaintThemeAlignedImage(canvas, view, browser_view,
                         theme_provider->GetImageSkiaNamed(theme_resource_id));
  return true;
}

// static
SkColor ThemedBackground::GetClassicTabLineColor(const views::View* view) {
  // Chrome 66: ThemeService::GetSeparatorColor().
  constexpr SkAlpha kAlpha = 0x40;
  constexpr float kMinContrast = 1.1465f;
  const ui::ColorProvider* const colors = view->GetColorProvider();
  const SkColor tab = colors->GetColor(kColorToolbar);
  const SkColor frame = colors->GetColor(
      GetThemeChoiceInfo(ThemeChoice::kFrameTheme, view).second);
  const auto luminance_on = [](SkColor line, SkColor under, SkAlpha alpha) {
    return color_utils::GetRelativeLuminance(
        color_utils::AlphaBlend(line, under, alpha));
  };
  const float tab_luminance = color_utils::GetRelativeLuminance(tab);
  const float frame_luminance = color_utils::GetRelativeLuminance(frame);

  // A light tab darkens the frame around it, a dark one lightens it, if that's
  // still possible.
  const bool lighten = tab_luminance < frame_luminance;
  SkColor line = lighten ? SK_ColorWHITE : SK_ColorBLACK;
  float luminance = luminance_on(line, frame, kAlpha);
  if (color_utils::GetContrastRatio(luminance, frame_luminance) >=
      kMinContrast) {
    return SkColorSetA(line, kAlpha);
  }

  // The other way around, if it's still different enough from the tab.
  line = lighten ? SK_ColorBLACK : SK_ColorWHITE;
  luminance = luminance_on(line, frame, kAlpha);
  if (color_utils::GetContrastRatio(luminance, tab_luminance) >=
      color_utils::GetContrastRatio(luminance, frame_luminance)) {
    return SkColorSetA(line, kAlpha);
  }

  // Or as if the line was on the tab.
  const float wanted = luminance_on(line, tab, kAlpha);
  int alpha = 128;
  for (int delta = lighten ? 64 : -64; delta != 0; delta /= 2) {
    luminance = luminance_on(line, frame, static_cast<SkAlpha>(alpha));
    if (luminance == wanted) {
      break;
    }
    alpha += luminance < wanted ? -delta : delta;
  }
  return SkColorSetA(line, std::clamp(alpha, 0, 255));
}

// static
void ThemedBackground::PaintClassicToolbarTopEdge(
    gfx::Canvas* canvas,
    const views::View* frame_view,
    const BrowserView* browser_view,
    bool full_corners) {
  if (!browser_view->IsToolbarVisible()) {
    return;
  }
  const views::View* const toolbar = browser_view->toolbar();
  const gfx::Rect bounds = views::View::ConvertRectToTarget(
      toolbar, frame_view, toolbar->GetLocalBounds());

  if (classic::Numbers().has_drawn_tabs) {
    // Chrome 66: BrowserView::Paint1pxHorizontalLine(). One pixel of the
    // screen, whatever the scale.
    gfx::ScopedCanvas scoped_canvas(canvas);
    const float scale = canvas->UndoDeviceScaleFactor();
    // On glass it meets the lines at the sides, 1 px beside the toolbar.
    const int beside = full_corners ? 1 : 0;
    const int left = base::ClampFloor((bounds.x() - beside) * scale);
    canvas->FillRect(
        gfx::Rect(left, base::ClampRound(bounds.y() * scale) - 1,
                  base::ClampCeil((bounds.right() + beside) * scale) - left, 1),
        GetClassicTabLineColor(frame_view));
    return;
  }

  ui::ResourceBundle& rb = ui::ResourceBundle::GetSharedInstance();
  const gfx::ImageSkia* const left =
      rb.GetImageSkiaNamed(IDR_CONTENT_TOP_LEFT_CORNER);
  const gfx::ImageSkia* const center =
      rb.GetImageSkiaNamed(IDR_CONTENT_TOP_CENTER);
  const gfx::ImageSkia* const right =
      rb.GetImageSkiaNamed(IDR_CONTENT_TOP_RIGHT_CORNER);

  // The pictures' top 2 rows are the shadow (Chrome 5's split_point,
  // kFrameShadowThickness * 2); the rest is under the toolbar anyway.
  // PaintClassicToolbarShine() draws what shows there.
  const int y = bounds.y() - kShadowRows;
  const int corner_rows = full_corners ? left->height() : kShadowRows;
  canvas->DrawImageInt(*left, 0, 0, left->width(), corner_rows,
                       bounds.x() - kCornerOutside, y, left->width(),
                       corner_rows, false);
  // Between the corners. Chrome 5's are 3 px wide, all of it beside the
  // toolbar. Chrome 25's go on for 3 px above it.
  const int corner_inside = left->width() - kCornerOutside;
  canvas->TileImageInt(*center, 0, 0, bounds.x() + corner_inside, y,
                       bounds.width() - 2 * corner_inside, kShadowRows);
  canvas->DrawImageInt(*right, 0, 0, right->width(), corner_rows,
                       bounds.right() + kCornerOutside - right->width(), y,
                       right->width(), corner_rows, false);
}

// static
int ThemedBackground::GetClassicTabStripIndent(bool has_avatar) {
  if (!has_avatar) {
    return classic::Numbers().tab_strip_indent;
  }
  return kAvatarLeftSpace +
         ui::ResourceBundle::GetSharedInstance()
             .GetImageSkiaNamed(IDR_OTR_ICON)
             ->width() +
         classic::Numbers().incognito_avatar_gap;
}

// static
gfx::Rect ThemedBackground::GetClassicAvatarBounds(
    const views::View* frame,
    const BrowserView* browser_view) {
  const views::View* const tabs = browser_view->tab_strip_view();
  const gfx::ImageSkia* const spy =
      ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(IDR_OTR_ICON);
  const gfx::Rect tab_bounds =
      views::View::ConvertRectToTarget(tabs, frame, tabs->GetLocalBounds());

  // Chrome 5's LayoutOTRAvatar() and PaintOTRAvatar(). It stands 1 px above the
  // toolbar. Maximized there's less space, and it loses as much at the top as
  // at the bottom.
  const int bottom = tab_bounds.y() + classic::Numbers().tab_height - 1;
  int height = spy->height();
  if (frame->GetWidget() && frame->GetWidget()->IsMaximized()) {
    const int top = tab_bounds.y() + classic::Numbers().tabs_above_screen +
                    classic::Numbers().incognito_avatar_top_maximized;
    height = std::min(height, bottom - top);
  }
  return gfx::Rect(
      tab_bounds.x() - classic::Numbers().incognito_avatar_gap - spy->width(),
      bottom - height, spy->width(), std::max(height, 0));
}

// static
void ThemedBackground::PaintClassicIncognitoAvatar(
    gfx::Canvas* canvas,
    const views::View* frame,
    const BrowserView* browser_view) {
  if (!browser_view->GetIncognito() || !browser_view->GetTabStripVisible() ||
      !browser_view->tab_strip_view()) {
    return;
  }
  const gfx::ImageSkia* const spy =
      ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(IDR_OTR_ICON);
  const gfx::Rect bounds = GetClassicAvatarBounds(frame, browser_view);
  canvas->DrawImageInt(*spy, 0, (spy->height() - bounds.height()) / 2,
                       spy->width(), bounds.height(), bounds.x(), bounds.y(),
                       bounds.width(), bounds.height(), false);
}

// static
void ThemedBackground::PaintClassicToolbarShine(
    gfx::Canvas* canvas,
    const views::View* toolbar,
    const BrowserView* browser_view) {
  if (!classic::Numbers().has_toolbar_shine) {
    return;
  }
  ui::ResourceBundle& rb = ui::ResourceBundle::GetSharedInstance();
  const gfx::ImageSkia* const left =
      rb.GetImageSkiaNamed(IDR_CONTENT_TOP_LEFT_CORNER);
  const gfx::ImageSkia* const center =
      rb.GetImageSkiaNamed(IDR_CONTENT_TOP_CENTER);
  const gfx::ImageSkia* const right =
      rb.GetImageSkiaNamed(IDR_CONTENT_TOP_RIGHT_CORNER);

  // The part of each picture that PaintClassicToolbarTopEdge() left out.
  const int width = toolbar->width();
  const int corner_inside = left->width() - kCornerOutside;
  const int rows = std::min(toolbar->height(), left->height() - kShadowRows);
  canvas->DrawImageInt(*left, kCornerOutside, kShadowRows, corner_inside, rows,
                       0, 0, corner_inside, rows, false);
  // Only GlassBrowserFrameView drew the line between the corners. The drawn
  // frame, the one with a theme, stopped at its `split_point`.
  if (!views::IsViewClass<OpaqueBrowserFrameView>(
          browser_view->browser_widget()->GetFrameView())) {
    canvas->TileImageInt(*center, 0, kShadowRows, corner_inside, 0,
                         width - 2 * corner_inside, rows);
  }
  canvas->DrawImageInt(*right, 0, kShadowRows, corner_inside, rows,
                       width - corner_inside, 0, corner_inside, rows, false);
}

// static
bool ThemedBackground::IsClassicGlass(const views::View* view,
                                      const BrowserView* browser_view) {
  return view->GetWidget()->ShouldUseNativeFrame()
#if BUILDFLAG(IS_WIN)
         && !ShouldBrowserCustomDrawTitlebar(
                const_cast<BrowserView*>(browser_view))
#endif
      ;
}

// static
int ThemedBackground::GetClassicBackgroundTabImageId(
    const views::View* view,
    const BrowserView* browser_view) {
  // Chrome 5 had a picture for glass (IDR_THEME_TAB_BACKGROUND_V), one for
  // normal and one for incognito windows.
  const views::Widget* const widget = view->GetWidget();
  if (classic::Numbers().has_tabs_for_drawn_frame
          ? IsClassicGlass(view, browser_view)
          : widget->ShouldUseNativeFrame()) {
    return IDR_THEME_TAB_BACKGROUND_V;
  }
  if (browser_view->GetIncognito()) {
    return widget->ShouldPaintAsActive()
               ? IDR_THEME_TAB_BACKGROUND_INCOGNITO
               : IDR_THEME_TAB_BACKGROUND_INCOGNITO_INACTIVE;
  }
  return widget->ShouldPaintAsActive() ? IDR_THEME_TAB_BACKGROUND
                                       : IDR_THEME_TAB_BACKGROUND_INACTIVE;
}

// static
gfx::Point ThemedBackground::GetClassicFrameImageOrigin(
    const views::View* view,
    const BrowserView* browser_view) {
  // The sum is the same as in PaintThemeAlignedImage().
  gfx::Point origin;
  views::View::ConvertPointToTarget(view, browser_view, &origin);
  origin.Offset(0, ThemeProperties::kFrameHeightAboveTabs);
  if (browser_view->theme_background_y_offset()) {
    origin.set_y(origin.y() + *browser_view->theme_background_y_offset());
  }
  return origin;
}

gfx::Point ThemedBackground::GetClassicToolbarImageOrigin(
    const views::View* view,
    const BrowserView* browser_view) {
  // Where `view` is inside the browser window.
  gfx::Point origin;
  views::View::ConvertPointToTarget(view, browser_view, &origin);
  // Measure down from the top of the tab strip instead of the window.
  if (const views::View* const tab_strip = browser_view->tab_strip_view()) {
    gfx::Point tab_strip_origin;
    views::View::ConvertPointToTarget(tab_strip, browser_view,
                                      &tab_strip_origin);
    origin.set_y(origin.y() - tab_strip_origin.y());
  }
  return origin;
}

void ThemedBackground::PaintThemeAlignedImage(gfx::Canvas* canvas,
                                              const views::View* view,
                                              const BrowserView* browser_view,
                                              gfx::ImageSkia* image) {
  // Get the origin of this view and translate it to coordinate system of the
  // BrowserView.
  gfx::Point pos;
  views::View::ConvertPointToTarget(view, browser_view, &pos);

  // Add in the translation to account for positioning of the theme image
  // relative of the origin of BrowserView.
  pos.Offset(0, ThemeProperties::kFrameHeightAboveTabs);

  if (browser_view->theme_background_y_offset()) {
    pos.set_y(pos.y() + *browser_view->theme_background_y_offset());
  }

  // Make sure the the background will cover the entire clip path region.
  // TODO(crbug.com/41344902): Remove the clip code and just use local bounds
  // once the pixel canvas is enabled on all aura platforms.
  SkPath clip_path = view->clip_path();
  SkRect rect = clip_path.getBounds();
  const gfx::Rect bounds =
      !clip_path.isEmpty()
          ? gfx::Rect(rect.x(), rect.y(), rect.width(), rect.height())
          : view->GetLocalBounds();
  canvas->TileImageInt(*image, pos.x(), pos.y(), bounds.x(), bounds.y(),
                       bounds.width(), bounds.height(), 1.0f,
                       SkTileMode::kRepeat, SkTileMode::kMirror);
}

void ThemedBackground::PaintBackground(gfx::Canvas* canvas,
                                       const views::View* view,
                                       const BrowserView* browser_view,
                                       ThemeChoice theme_choice) {
  bool painted =
      PaintThemeCustomImage(canvas, view, browser_view, theme_choice);
  if (!painted) {
    canvas->DrawColor(view->GetColorProvider()->GetColor(
        GetThemeChoiceInfo(theme_choice, view).second));
  }
}

std::optional<SkColor> ThemedBackground::GetBackgroundColor(
    const views::View* view,
    const BrowserView* browser_view,
    ThemeChoice theme_choice) {
  std::pair<int, ui::ColorId> theme_choice_info =
      GetThemeChoiceInfo(theme_choice, view);
  const bool will_be_painted =
      WillPaintCustomImage(view, theme_choice_info.first);
  if (!will_be_painted) {
    return view->GetColorProvider()->GetColor(theme_choice_info.second);
  }

  return std::nullopt;
}
