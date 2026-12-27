// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_INFOBARS_CLASSIC_INFOBAR_H_
#define CHROME_BROWSER_UI_VIEWS_INFOBARS_CLASSIC_INFOBAR_H_

#include <memory>

#include "base/scoped_multi_source_observation.h"
#include "components/infobars/core/infobar_delegate.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/view.h"
#include "ui/views/view_observer.h"
#include "ui/views/view_tracker.h"

namespace views {
class Background;
}

// How the bars above a page look in Chrome 5 and 25. 156's own classes still do
// the work, this is only what they're painted with.

// The spaces in a bar, the same in both.
inline constexpr int kClassicInfoBarEdgePadding = 6;
inline constexpr int kClassicInfoBarIconLabelSpacing = 6;
inline constexpr int kClassicInfoBarButtonSpacing = 10;
inline constexpr int kClassicInfoBarEndOfLabelSpacing = 16;
inline constexpr int kClassicInfoBarCloseButtonSpacing = 12;

// Links in a bar.
inline constexpr SkColor kClassicInfoBarLinkColor = SkColorSetRGB(0, 102, 204);

// Two colors, by what the bar is about, and the line at the bottom.
std::unique_ptr<views::Background> CreateClassicInfoBarBackground(
    infobars::InfoBarDelegate::InfoBarIdentifier identifier);

// The era's icon for this bar. Bars that old Chromes didn't have keep the icon
// that 156 gives them.
ui::ImageModel GetClassicInfoBarIcon(const infobars::InfoBarDelegate& delegate);

// The buttons in a bar. Chrome 5: Windows' own. Chrome 25: pictures.
class ClassicInfoBarButton : public views::MdTextButton {
  METADATA_HEADER(ClassicInfoBarButton, views::MdTextButton)

 public:
  ClassicInfoBarButton(PressedCallback callback, const std::u16string& text);
  ~ClassicInfoBarButton() override;

  // views::MdTextButton:
  void PaintButtonContents(gfx::Canvas* canvas) override;
  void UpdateBackgroundColor() override;
};

// Chrome 25: every bar has a small arrow at its top that points at the icon in
// the address bar. It's drawn over the toolbar, so it can't be a part of the
// bar. This one lies over all the bars of a window and lets the mouse through.
class ClassicInfoBarArrows : public views::View, public views::ViewObserver {
  METADATA_HEADER(ClassicInfoBarArrows, views::View)

 public:
  // As high as an arrow can be, with its line.
  static constexpr int kMaxHeight = 25;

  ClassicInfoBarArrows();
  ~ClassicInfoBarArrows() override;

  // What the arrows point at.
  void SetTarget(views::View* target);

  // How high the arrow of this bar is. 0 without one.
  int GetArrowHeight(const views::View* infobar) const;

  // views::View:
  void OnPaint(gfx::Canvas* canvas) override;

  // views::ViewObserver:
  void OnViewBoundsChanged(views::View* observed_view) override;
  void OnViewIsDeleting(views::View* observed_view) override;

 private:
  views::ViewTracker target_;

  // The target and what it's in, for when they move without the bars.
  base::ScopedMultiSourceObservation<views::View, views::ViewObserver>
      observations_{this};
};

#endif  // CHROME_BROWSER_UI_VIEWS_INFOBARS_CLASSIC_INFOBAR_H_
