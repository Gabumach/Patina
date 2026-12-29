// Copyright 2015 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/layout_constants.h"

#include "base/notreached.h"
#include "build/build_config.h"
#include "chrome/browser/ui/tabs/features.h"
#include "chrome/browser/ui/ui_features.h"
#include "components/omnibox/common/omnibox_features.h"
#include "ui/base/pointer/touch_ui_controller.h"
#include "ui/base/ui_base_features.h"
#include "ui/classic/classic_era.h"
#include "ui/gfx/geometry/insets.h"

#if BUILDFLAG(IS_CHROMEOS)
#include "chromeos/constants/chromeos_features.h"
#endif

int GetLayoutConstant(LayoutConstant constant) {
  const bool touch_ui = ui::TouchUiController::Get()->touch_ui();
  switch (constant) {
    case LayoutConstant::kAppMenuProfileRowAvatarIconSize:
      return 24;
    case LayoutConstant::kAppMenuMaximumCharacterLength:
      return 30;
    case LayoutConstant::kAppMenuButtonImageLabelPadding:
      return features::IsToolbarGlowUpEnabled() ? 4 : 2;
    case LayoutConstant::kBookmarkBarHeight:
      // Chrome 5: 1 above the buttons, 2 below, the last being the line.
      // (156: 6 more than the buttons.)
      return GetLayoutConstant(LayoutConstant::kBookmarkBarButtonHeight) + 3;
    case LayoutConstant::kBookmarkBarButtonHeight:
      return touch_ui ? 36 : classic::Numbers().bookmark_button_height;
    case LayoutConstant::kBookmarkBarButtonPadding:
      return 0;  // 156: kToolbarElementPadding
    case LayoutConstant::kBookmarkBarButtonImageLabelPadding:
      // Chrome 5: 5, kIconTextPadding (156: 6).
      return classic::Numbers().bookmark_icon_gap;
    case LayoutConstant::kWebAppMenuButtonSize:
      return 24;
    case LayoutConstant::kWebAppPageActionIconSize:
      // We must limit the size of icons in the title bar to avoid vertically
      // stretching the container view.
      return 16;
    case LayoutConstant::kLocationBarBubbleFontVerticalPadding:
      return 2;
    case LayoutConstant::kLocationBarBubbleAnchorVerticalInset:
      return 1;
    case LayoutConstant::kLocationBarChildInteriorPadding:
      return 3;
    case LayoutConstant::kLocationBarChildInternalSpacing:
      return touch_ui ? 10 : 4;
    case LayoutConstant::kLocationBarChildCornerRadius:
      return 12;
    case LayoutConstant::kLocationBarChipIconSize:
      return 16;
    case LayoutConstant::kLocationBarChipPadding:
      return 4;
    case LayoutConstant::kLocationBarElementPadding:
      return touch_ui ? 3 : 2;
    case LayoutConstant::kLocationBarPageInfoIconVerticalPadding:
      return touch_ui ? 3 : 5;
    case LayoutConstant::kLocationBarPageInfoIconLabelExtraTrailingPadding:
      return 4;
    case LayoutConstant::kLocationBarPageInfoIconDangerousLeadingPadding:
      return 6;
    case LayoutConstant::kLocationBarPageInfoIconDangerousTrailingPadding:
      return 10;
    case LayoutConstant::kLocationBarTrailingDecorationEdgePadding:
      return touch_ui ? 3 : 12;
    case LayoutConstant::kLocationBarTrailingDecorationInnerPadding:
      return touch_ui ? 3 : 8;
    case LayoutConstant::kLocationBarHeight:
      // Chrome 5: 29, the height of its address bar picture (156: 34).
      return touch_ui ? 36 : classic::Numbers().address_bar_height;
    // LINT.IfChange(LocationBarIconSize)
    case LayoutConstant::kLocationBarIconSize:
      return touch_ui ? 20 : 16;
    // LINT.ThenChange(//chrome/browser/ui/omnibox/omnibox_edit_model.cc:SuperGIconSize)
    case LayoutConstant::kLocationBarIconLabelBubbleSpaceBesideSeparator:
      return 8;
    case LayoutConstant::kLocationBarIconLabelBubbleSeparatorWidth:
      return 1;
    case LayoutConstant::kLocationBarLeadingIconSize:
      return GetLayoutConstant(LayoutConstant::kLocationBarIconSize);
    case LayoutConstant::kLocationBarTrailingIconSize:
      return 20;
    case LayoutConstant::kNewTabButtonLeadingMargin:
      return 0;
    case LayoutConstant::kStarRatingIconSize:
      return 14;
    case LayoutConstant::kTabAfterTitlePadding:
      return touch_ui ? 8 : 4;
    case LayoutConstant::kTabAlertIndicatorCaptureIconWidth:
      return 16;
    case LayoutConstant::kTabAlertIndicatorIconWidth:
      return touch_ui ? 12 : 16;
    case LayoutConstant::kTabCloseButtonSize:
      return classic::Numbers().tab_close_button_size;
    case LayoutConstant::kTabHeight:
      // The part of a tab above the toolbar, and the part the toolbar covers.
      return classic::Numbers().tab_height +
             GetLayoutConstant(LayoutConstant::kTabstripToolbarOverlap);
    case LayoutConstant::kTabStripHeight:
      return GetLayoutConstant(LayoutConstant::kTabHeight) +
             GetLayoutConstant(LayoutConstant::kTabStripPadding);
    case LayoutConstant::kTabStripPadding:
      // Chrome 5: no extra space under the tabs; the toolbar starts right
      // under them (156: 6).
      return 0;
    case LayoutConstant::kTabSeparatorHeight:
      return touch_ui ? 24 : 20;
    case LayoutConstant::kTabPreTitlePadding:
      return classic::Numbers().tab_title_gap;
    case LayoutConstant::kTabVerticalPadding:
      return 6;
    case LayoutConstant::kTabHorizontalPadding:
      return 8;
    case LayoutConstant::kTabStackDistance:
      return touch_ui ? 4 : 6;
    case LayoutConstant::kTabstripToolbarOverlap:
      return 2;
    case LayoutConstant::kToolbarButtonHeight:
      return touch_ui ? 48 : classic::Numbers().toolbar_button_height;
    case LayoutConstant::kToolbarButtonIconSize:
      return touch_ui ? kDefaultTouchableIconSize
                      : kDefaultIconSizeChromeRefresh;
    case LayoutConstant::kToolbarDividerCornerRadius:
      return 1;
    case LayoutConstant::kToolbarDividerHeight:
      return touch_ui ? 20 : 16;
    case LayoutConstant::kToolbarDividerSpacing:
      return 9;
    case LayoutConstant::kToolbarDividerWidth:
      return 2;
    case LayoutConstant::kToolbarElementPadding:
      return touch_ui ? 0 : 4;
    case LayoutConstant::kToolbarIconDefaultMargin:
      return touch_ui ? 0 : 2;
    case LayoutConstant::kToolbarButtonRefreshExpandedMargin:
      return 5;
    case LayoutConstant::kLocationBarMargin:
      // Chrome 5: none, the star and go buttons touch the address bar (156: 9).
      return 0;
    case LayoutConstant::kSidePanelInset:
      return 8;
    case LayoutConstant::kPageInfoIconSize:
      return 20;
    case LayoutConstant::kDownloadIconSize:
      return 20;
    case LayoutConstant::kMainBackgroundRegionCornerRadius:
    case LayoutConstant::kToolbarCornerRadius:
      return 8;
    case LayoutConstant::kVerticalTabCornerRadius:
      return classic::Numbers().side_tab_corner_radius;
    case LayoutConstant::kVerticalTabHeight:
    case LayoutConstant::kVerticalTabPinnedHeight:
      return classic::Numbers().side_tab_height;
    case LayoutConstant::kVerticalTabMinWidth:
      return 32;
    case LayoutConstant::kVerticalTabStripHorizontalPadding:
    case LayoutConstant::kVerticalTabStripUncollapsedVerticalPadding:
      return classic::Numbers().side_tabs_margin;
    case LayoutConstant::kVerticalTabStripCollapsedVerticalPadding:
      return classic::Numbers().side_tab_gap;
    case LayoutConstant::kVerticalTabStripComboButtonIconSize:
      return 18;
    case LayoutConstant::kVerticalTabStripButtonIconSize:
      return 20;
    case LayoutConstant::kVerticalTabStripTopButtonPadding:
      return 4;
    case LayoutConstant::kVerticalTabStripFlatEdgeButtonPadding:
      return 2;
    case LayoutConstant::kVerticalTabStripTopButtonContainerHeight:
      return 28;
    case LayoutConstant::kVerticalTabStripNewTabButtonSize:
      return 32;
    case LayoutConstant::kVerticalTabStripCollapseButtonSize:
      return 32;
    case LayoutConstant::kVerticalTabStripTopContainerButtonSize:
      return 28;
    case LayoutConstant::kVerticalTabPinnedBorderThickness:
      return 1;
    default:
      break;
  }
  NOTREACHED();
}

gfx::Insets GetLayoutInsets(LayoutInset inset) {
  const bool touch_ui = ui::TouchUiController::Get()->touch_ui();
  switch (inset) {
    case DOWNLOAD_ICON:
      return gfx::Insets(4);

    case DOWNLOAD_ROW:
      return gfx::Insets::VH(8, 20);

    case LOCATION_BAR_ICON_INTERIOR_PADDING:
      return gfx::Insets::VH(2, 2);

    case LOCATION_BAR_PAGE_INFO_ICON_PADDING:
      return touch_ui ? gfx::Insets::VH(5, 10) : gfx::Insets::VH(4, 4);

    case LOCATION_BAR_PAGE_ACTION_ICON_PADDING:
      return touch_ui ? gfx::Insets::VH(5, 10)
                      : (features::IsPageActionsElevatedToolbarEnabled()
                             ? gfx::Insets::VH(3, 3)
                             : gfx::Insets::VH(2, 2));

    case TOOLBAR_ACTION_VIEW: {
      // TODO(afakhry): Unify all toolbar button sizes on all platforms.
      // https://crbug.com/40567493.
      return gfx::Insets(touch_ui ? 10 : 0);
    }

    case TOOLBAR_BUTTON:
      return gfx::Insets(touch_ui ? 12 : 7);

    case BROWSER_APP_MENU_CHIP_PADDING:
      if (touch_ui) {
        return GetLayoutInsets(TOOLBAR_BUTTON);
      } else {
        return gfx::Insets::TLBR(7, 4, 7, 6);
      }

    case WEB_APP_APP_MENU_CHIP_PADDING:
      return gfx::Insets::TLBR(0, 4, 0, 6);

    case WEB_APP_UNINSTALL_BUTTON_PADDING:
      return gfx::Insets::TLBR(0, 8, 0, 8);

    case AVATAR_CHIP_PADDING:
      if (touch_ui) {
        return GetLayoutInsets(TOOLBAR_BUTTON);
      } else {
        return gfx::Insets::TLBR(7, 10, 7, 4);
      }

    case TOOLBAR_INTERIOR_MARGIN:
      // Chrome 5: 4 above the buttons, 4 below, 3 before the back button and
      // 2 after the wrench (156: 6 on every side).
      if (touch_ui) {
        return gfx::Insets::VH(4, 0);
      } else {
        const classic::EraNumbers& era = classic::Numbers();
        return gfx::Insets::TLBR(era.toolbar_top, era.toolbar_left,
                                 era.toolbar_bottom, era.toolbar_right);
      }

    case WEBUI_TAB_STRIP_TOOLBAR_INTERIOR_MARGIN:
      return gfx::Insets::VH(4, 0);

    case VERTICAL_TAB_STRIP_BOTTOM_BUTTON_UNCOLLAPSED:
      return gfx::Insets::VH(5, 14);

    case VERTICAL_TAB_STRIP_BOTTOM_BUTTON_COLLAPSED:
      return gfx::Insets::VH(5, 6);
  }
  NOTREACHED();
}
