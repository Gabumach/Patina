// Copyright 2025 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/tabs/vertical/vertical_tab_strip_bottom_container.h"

#include <algorithm>
#include <string>

#include "base/functional/bind.h"
#include "chrome/browser/ui/browser_element_identifiers.h"
#include "chrome/browser/ui/classic_era/theme_pictures.h"
#include "chrome/browser/ui/layout_constants.h"
#include "chrome/browser/ui/tabs/vertical_tab_strip_state_controller.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/vertical_tab_strip_region_view.h"
#include "chrome/browser/ui/views/tabs/shared/new_tab_button.h"
#include "chrome/browser/ui/views/tabs/shared/tab_strip_flat_edge_button.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "ui/actions/actions.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/classic/classic_era.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/animation/ink_drop_host.h"
#include "ui/views/controls/label.h"
#include "ui/views/view_class_properties.h"

namespace {

// Chrome 14: side_tab_strip.cc. A row like the tabs: a plus and "New Tab".
class NewTabRow : public shared::NewTabButton {
  METADATA_HEADER(NewTabRow, shared::NewTabButton)

 public:
  explicit NewTabRow(BrowserWindowInterface* browser)
      : NewTabButton(
            browser,
            GetLayoutConstant(LayoutConstant::kVerticalTabHeight),
            GetLayoutConstant(LayoutConstant::kVerticalTabStripButtonIconSize),
            classic::Numbers().side_tab_corner_radius) {
    // Instead of today's plus and circle.
    SetIconOpacity(0);
    views::InkDrop::Get(this)->SetMode(views::InkDropHost::InkDropMode::OFF);
  }

  // views::View:
  void OnPaintBackground(gfx::Canvas* canvas) override {
    const classic::EraNumbers& era = classic::Numbers();
    const int opacity =
        GetState() == STATE_HOVERED || GetState() == STATE_PRESSED
            ? std::max(era.side_tab_hover_opacity, 45)
            : 0;
    if (opacity > 0) {
      cc::PaintFlags flags;
      flags.setAntiAlias(true);
      flags.setColor(SkColorSetA(era.side_tab_color, opacity * 255 / 100));
      canvas->DrawRoundRect(GetLocalBounds(), era.side_tab_corner_radius,
                            flags);
    }
  }
  void PaintButtonContents(gfx::Canvas* canvas) override {
    const classic::EraNumbers& era = classic::Numbers();
    const gfx::ImageSkia picture =
        classic::GetWindowIcon(*this, IDR_CLASSIC_SIDE_NEW_TAB);
    const int space = (height() - picture.height()) / 2;
    const std::u16string text = l10n_util::GetStringUTF16(IDS_ACCNAME_NEWTAB);
    const int text_x = space + picture.width() + era.side_tab_title_gap;
    const int text_width = width() - text_x - space;
    if (text_width < picture.width()) {
      // Narrow tabs, only the icons are left.
      canvas->DrawImageInt(picture, (width() - picture.width()) / 2, space);
      return;
    }
    canvas->DrawImageInt(
        picture, GetMirroredXWithWidthInView(space, picture.width()), space);
    canvas->DrawStringRect(
        // Not the button's own font, which is bold.
        text, gfx::FontList(),
        classic::IsDarkWindow(*this) ? SK_ColorWHITE
                                     : SkColor{era.side_tab_text_color},
        GetMirroredRect(gfx::Rect(text_x, 0, text_width, height())));
  }
  void StateChanged(ButtonState old_state) override {
    NewTabButton::StateChanged(old_state);
    SchedulePaint();
  }
};

BEGIN_METADATA(NewTabRow)
END_METADATA

}  // namespace

VerticalTabStripBottomContainer::VerticalTabStripBottomContainer(
    tabs::VerticalTabStripStateController* state_controller,
    actions::ActionItem* root_action_item,
    BrowserWindowInterface* browser,
    base::RepeatingClosure record_new_tab_button_pressed)
    : browser_(browser), root_action_item_(root_action_item) {
  SetProperty(views::kElementIdentifierKey,
              kVerticalTabStripBottomContainerElementId);

  auto new_tab_button = std::make_unique<NewTabRow>(browser_);
  new_tab_button->SetOnContextMenuWillShowCallback(base::BindRepeating(
      &VerticalTabStripBottomContainer::OnNewTabButtonContextMenuWillShow,
      base::Unretained(this)));
  new_tab_button->SetOnContextMenuClosedCallback(base::BindRepeating(
      &VerticalTabStripBottomContainer::OnNewTabButtonContextMenuClosed,
      base::Unretained(this)));

  new_tab_button_pressed_subscription_ =
      new_tab_button->RegisterWillInvokeActionCallback(
          record_new_tab_button_pressed);

  new_tab_button_ = AddChildView(std::move(new_tab_button));

  OnCollapseStateChanged(state_controller->GetCollapseState());
  collapsed_state_change_subscription_ =
      state_controller->RegisterOnCollapseChanged(base::BindRepeating(
          &VerticalTabStripBottomContainer::OnCollapseStateChanged,
          base::Unretained(this)));
}

VerticalTabStripBottomContainer::~VerticalTabStripBottomContainer() = default;


bool VerticalTabStripBottomContainer::IsPositionInWindowCaption(
    const gfx::Point& point) {
  for (views::View* child : children()) {
    if (!child->GetVisible()) {
      continue;
    }
    gfx::Point point_in_child = point;
    views::View::ConvertPointToTarget(this, child, &point_in_child);
    if (child->HitTestPoint(point_in_child)) {
      return false;
    }
  }
  return true;
}

void VerticalTabStripBottomContainer::OnCollapseStateChanged(
    tabs::VerticalTabStripCollapseState state) {
  // Updating the styles immediately at start of the animation by including
  // collapsing state.
  UpdateButtonStyles(state != tabs::VerticalTabStripCollapseState::kExpanded);
}

void VerticalTabStripBottomContainer::OnNewTabButtonContextMenuWillShow() {
  BrowserView* browser_view = BrowserView::GetBrowserViewForBrowser(browser_);
  CHECK(browser_view);
  CHECK(browser_view->tab_strip_view());
  expand_on_hover_lock_ = browser_view->tab_strip_view()->GetExpandOnHoverLock(
      ExpandOnHoverLockType::kKeepCurrentState);
}

void VerticalTabStripBottomContainer::OnNewTabButtonContextMenuClosed() {
  expand_on_hover_lock_.reset();
}

void VerticalTabStripBottomContainer::UpdateButtonStyles(bool collapsed) {
  auto orientation = collapsed ? views::LayoutOrientation::kVertical
                               : views::LayoutOrientation::kHorizontal;

  // Setting button's layout based on collapsed state
  SetOrientation(orientation);
  SetCrossAxisAlignment(collapsed ? views::LayoutAlignment::kStretch
                                  : views::LayoutAlignment::kStart);

  new_tab_button_->SetProperty(
      views::kFlexBehaviorKey,
      views::FlexSpecification(
          orientation, views::MinimumFlexSizeRule::kScaleToMinimum,
          collapsed ? views::MaximumFlexSizeRule::kPreferred
                    : views::MaximumFlexSizeRule::kUnbounded,
          false, views::MinimumFlexSizeRule::kPreferred));

  new_tab_button_->SetInsets(GetLayoutInsets(
      collapsed ? LayoutInset::VERTICAL_TAB_STRIP_BOTTOM_BUTTON_COLLAPSED
                : LayoutInset::VERTICAL_TAB_STRIP_BOTTOM_BUTTON_UNCOLLAPSED));
}

BEGIN_METADATA(VerticalTabStripBottomContainer)
END_METADATA
