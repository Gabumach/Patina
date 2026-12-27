// Copyright 2011 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/infobars/infobar_container_view.h"

#include <algorithm>
#include <memory>
#include <numeric>

#include "chrome/browser/ui/browser_element_identifiers.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/view_ids.h"
#include "chrome/browser/ui/views/infobars/classic_infobar.h"
#include "chrome/browser/ui/views/infobars/infobar_view.h"
#include "chrome/grit/generated_resources.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/compositor/layer.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/insets_f.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/bubble/bubble_border.h"
#include "ui/views/cascading_property.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/widget/widget.h"

// Chrome 5: every bar has its own line at the bottom. 156 originally: 1.
constexpr int kSeparatorHeightDip = 0;

InfoBarContainerView::InfoBarContainerView(Delegate* delegate)
    : infobars::InfoBarContainerWithPriority(delegate) {
  // Views default to visible. InfoBarContainerView previously relied on its
  // initial layout pass to discover that it had no infobars and hide itself.
  // When startup layout is deferred while invisible, relying on layout causes
  // queries like UpdateWindowControlsOverlayAvailable() to see an empty
  // container as visible. Start hidden by default until infobars are added.
  SetVisible(false);
  SetID(VIEW_ID_INFO_BAR_CONTAINER);
  SetProperty(views::kElementIdentifierKey, kInfoBarContainerElementId);
  // 156 originally: a shadow below the last bar.
  classic_arrows_ = AddChildView(std::make_unique<ClassicInfoBarArrows>());
  views::SetCascadingColorProviderColor(this, views::kCascadingBackgroundColor,
                                        kColorToolbar);
  SetBackground(
      views::CreateSolidBackground(kColorInfoBarContentAreaSeparator));

  GetViewAccessibility().SetRole(ax::mojom::Role::kGroup);
  GetViewAccessibility().SetName(
      l10n_util::GetStringUTF8(IDS_ACCNAME_INFOBAR_CONTAINER));
}

InfoBarContainerView::~InfoBarContainerView() {
  RemoveAllInfoBarsForDestruction();
}

bool InfoBarContainerView::IsEmpty() const {
  // NOTE: Can't check if the size IsEmpty() since it's always 0-width.
  return GetPreferredSize().height() == 0;
}

void InfoBarContainerView::Layout(PassKey) {
  const auto set_bounds = [this](int top, View* child) {
    const int height = static_cast<InfoBarView*>(child)->computed_height();
    // Do not add separator dip if it's the first infobar. The first infobar
    // should be flush with the top of InfoBarContainerView.
    int add_separator_height =
        (child == children().front()) ? 0 : kSeparatorHeightDip;
    child->SetBounds(0, top + add_separator_height, width(), height);
    return child->bounds().bottom();
  };
  DCHECK_EQ(classic_arrows_, children().back());
  const int top = std::accumulate(children().begin(),
                                  std::prev(children().end()), 0, set_bounds);

  // From above the first bar, over the toolbar, to the last one.
  classic_arrows_->SetBounds(0, -ClassicInfoBarArrows::kMaxHeight, width(),
                             top + ClassicInfoBarArrows::kMaxHeight);
  RepaintClassicBars();
}

void InfoBarContainerView::OnBoundsChanged(const gfx::Rect& previous_bounds) {
  views::AccessiblePaneView::OnBoundsChanged(previous_bounds);
  // The arrows end at the toolbar: they get longer when the bookmark bar comes
  // in between.
  RepaintClassicBars();
}

void InfoBarContainerView::SetClassicArrowTarget(views::View* target) {
  classic_arrows_->SetTarget(target);
}

void InfoBarContainerView::RepaintClassicBars() {
  for (views::View* child : children()) {
    child->SchedulePaint();
  }
}

gfx::Size InfoBarContainerView::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  const auto enlarge_size = [this](const gfx::Size& size, const View* child) {
    const gfx::Size child_size = child->GetPreferredSize();
    int add_separator_height =
        (child == children().front()) ? 0 : kSeparatorHeightDip;
    return gfx::Size(
        std::max(size.width(), child_size.width()),
        size.height() + child_size.height() + add_separator_height);
  };
  DCHECK_EQ(classic_arrows_, children().back());
  return std::accumulate(children().cbegin(), std::prev(children().cend()),
                         gfx::Size(), enlarge_size);
}

void InfoBarContainerView::PlatformSpecificAddInfoBar(
    infobars::InfoBar* infobar,
    size_t position) {
  AddChildViewAt(static_cast<InfoBarView*>(infobar),
                 static_cast<int>(position));
}

void InfoBarContainerView::PlatformSpecificRemoveInfoBar(
    infobars::InfoBar* infobar) {
  RemoveChildView(static_cast<InfoBarView*>(infobar));
}

void InfoBarContainerView::PlatformSpecificWillRemoveInfoBar(
    infobars::InfoBar* infobar) {
  // If there are no pending infobars to surface, there's no need to track
  // focus for restoration, as no new infobar will immediately appear.
  if (!HasPendingInfoBars()) {
    restore_focus_on_next_shown_ = false;
    return;
  }

  auto* focus_manager = GetFocusManager();
  if (!focus_manager) {
    restore_focus_on_next_shown_ = false;
    return;
  }

  // Determine the currently focused view. In environments where the window
  // might not be fully active (e.g., Wayland during tests or under certain
  // window manager states), `GetFocusedView()` returns null. In these cases,
  // we must fall back to `GetStoredFocusView()` which tracks the view that
  // *will* receive focus when the widget becomes active.
  views::View* focused_view = focus_manager->GetFocusedView();
  if (!focused_view) {
    focused_view = focus_manager->GetStoredFocusView();
  }

  // Only restore focus to the next infobar if the focus currently resides
  // within the infobar being removed. This prevents stealing focus from
  // unrelated UI elements when a background infobar is dismissed.
  restore_focus_on_next_shown_ =
      static_cast<InfoBarView*>(infobar)->Contains(focused_view);
}

void InfoBarContainerView::PlatformSpecificInfoBarShown(
    infobars::InfoBar* infobar) {
  auto* info_bar_view = static_cast<InfoBarView*>(infobar);
  CHECK(info_bar_view);

  if (!restore_focus_on_next_shown_) {
    return;
  }

  // Reset the flag to ensure focus is only restored once per removal event.
  restore_focus_on_next_shown_ = false;

  // Prefer focusing the dismiss button if available, as it's the most common
  // interactive element. If the infobar lacks a dismiss button, fall back to
  // focusing the entire infobar view to maintain accessibility context.
  views::View* view_to_focus =
      info_bar_view->GetViewByElementId(InfoBarView::kDismissButtonElementId);
  if (!view_to_focus) {
    view_to_focus = info_bar_view;
  }

  views::Widget* widget = GetWidget();
  if (widget && !widget->IsActive() && GetFocusManager()) {
    GetFocusManager()->SetStoredFocusView(view_to_focus);
  } else {
    view_to_focus->RequestFocus();
  }
}

BEGIN_METADATA(InfoBarContainerView)
END_METADATA
