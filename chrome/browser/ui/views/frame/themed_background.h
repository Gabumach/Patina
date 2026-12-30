// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_FRAME_THEMED_BACKGROUND_H_
#define CHROME_BROWSER_UI_VIEWS_FRAME_THEMED_BACKGROUND_H_

#include <optional>

#include "base/memory/raw_ptr.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/gfx/geometry/point.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/views/background.h"

class BrowserView;

// Background which renders the appropriate toolbar/bookmarks/etc. background
// on a view which must be a descendant of the browser view in the hierarchy. If
// there is a background image, it will be painted or tiled appropriately.
class ThemedBackground : public views::Background {
 public:
  enum ThemeChoice { kToolbarTheme, kFrameTheme };
  // Construct a themed background for the specified browser.
  explicit ThemedBackground(BrowserView* browser_view,
                            ThemeChoice theme_choice = kToolbarTheme);

  ThemedBackground(const ThemedBackground& other) = delete;
  ThemedBackground& operator=(const ThemedBackground& other) = delete;

  // We need a mechanism to consistently paint theme custom images across
  // multiple views. Specifically, IDR_THEME_TOOLBAR and IDR_THEME_FRAME*, and
  // IDR_TAB* are
  // expected to be aligned. To do this we need:
  //   (1) A fixed reference point + coordinate system that all views can align
  //   on.
  //   (2) An agreement on the position of the theme custom image in this
  //   coordinate system.
  // This is complicated by the fact that for most platforms, Chrome also draws
  // the frame/border/shadow of the window itself, which we do not want themed.
  //
  // (1) The fixed reference point that we will use for all calculations is the
  // origin of the BrowserView in the coordinate system of the root view
  // (BrowserRootView). To provide an example: at the time of this writing, on a
  // standard tabbed window on Linux, this point is (16, 13).
  // (2) The origin of the theme custom image is set to 16 DIPs above the fixed
  // reference point. See kFrameHeightAboveTabs. This is an implementation
  // detail that theme authors have been relying on for many years. Continuing
  // our example, this point is (16, -3).
  //
  // Most views will be a child of BrowserView. This method handles painting the
  // theme custom image for these views. The math is straight forward. However,
  // the portion of the tab strip that is behind the tabs is painted by
  // views::FrameBackground. The logic there must be kept in sync with the logic
  // here. Continuing our example, the origin that FrameBackground starts
  // drawing at is (16, 10). Notice that this is 3 DIPS above the BrowserView!
  //
  // This method paints IDR_THEME_TOOLBAR if its exists. Returns whether or not
  // any painting occurred.
  static bool PaintThemeCustomImage(gfx::Canvas* canvas,
                                    const views::View* view,
                                    const BrowserView* browser_view,
                                    ThemeChoice theme_choice = kToolbarTheme);

  // Similar to PaintThemeCustomImage but the image is supplied.
  // Chrome 5: where the toolbar picture starts for `view`. Row 0 of the
  // picture is at the top of the tab strip, so the selected tab and the
  // toolbar under it show one continuous picture. Used by the toolbar (and
  // anything else painted with the toolbar theme) and by the selected tab.
  static gfx::Point GetClassicToolbarImageOrigin(
      const views::View* view,
      const BrowserView* browser_view);

  // Chrome 5: the picture that background tabs are filled with, and where it
  // starts for `view`, so that it lines up with the frame's picture.
  // On Windows 10 the frame can be drawn by us and still count as native,
  // that's what IsClassicGlass() is for.
  static bool IsClassicGlass(const views::View* view,
                             const BrowserView* browser_view);
  static int GetClassicBackgroundTabImageId(const views::View* view,
                                            const BrowserView* browser_view);
  static gfx::Point GetClassicFrameImageOrigin(const views::View* view,
                                               const BrowserView* browser_view);

  // Where the first tab starts, counted from the left end of the toolbar.
  // `has_avatar`: there's space for incognito's spy or the user's picture.
  static int GetClassicTabStripIndent(bool has_avatar);

  // Where these two are in `frame`. A picture of a user has the place of the
  // spy, whatever its own size is.
  static gfx::Rect GetClassicAvatarBounds(const views::View* frame,
                                          const BrowserView* browser_view);

  // Chrome 5: paints the incognito spy next to the tabs. For `frame`, the view
  // that paints the window's frame.
  static void PaintClassicIncognitoAvatar(gfx::Canvas* canvas,
                                          const views::View* frame,
                                          const BrowserView* browser_view);

  // Chrome 25: the light line under that shadow (not on the drawn frame), and
  // the round corners.
  static void PaintClassicToolbarShine(gfx::Canvas* canvas,
                                       const views::View* toolbar,
                                       const BrowserView* browser_view);

  // The line over the toolbar and around tabs, for eras with `has_drawn_tabs`.
  static SkColor GetClassicTabLineColor(const views::View* view);

  // Chrome 5: paints the thin shadow line along the top edge of the toolbar
  // (the top 2 rows of IDR_CONTENT_TOP_CENTER and its corner pieces), just
  // above the toolbar. The tabs paint over it, so it only shows between and
  // beside them. Called by the frame views, which paint before the tabs.
  // `full_corners`: draw the whole corner pictures (the glass frame, where
  // they also shade the sides of the toolbar), not just their top 2 rows.
  static void PaintClassicToolbarTopEdge(gfx::Canvas* canvas,
                                         const views::View* frame_view,
                                         const BrowserView* browser_view,
                                         bool full_corners = false);

  static void PaintThemeAlignedImage(gfx::Canvas* canvas,
                                     const views::View* view,
                                     const BrowserView* browser_view,
                                     gfx::ImageSkia* image);

  // Static version for painting this background, used by the SidePanel
  // background to paint this background as a part of its background.
  // TODO(pbos): Figure out if tab painting could reuse this logic.
  static void PaintBackground(gfx::Canvas* canvas,
                              const views::View* view,
                              const BrowserView* browser_view,
                              ThemeChoice theme_choice = kToolbarTheme);

  // Returns the theme-aware solid background color painted when
  // IDR_THEME_TOOLBAR does not exist; otherwise returns a nullptr.
  static std::optional<SkColor> GetBackgroundColor(
      const views::View* view,
      const BrowserView* browser_view,
      ThemeChoice theme_choice = kToolbarTheme);

  ThemeChoice GetThemeChoice() { return theme_choice_; }

 private:
  // views::Background:
  void Paint(gfx::Canvas* canvas, views::View* view) const override;

  const raw_ptr<BrowserView> browser_view_;
  ThemeChoice theme_choice_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_FRAME_THEMED_BACKGROUND_H_
