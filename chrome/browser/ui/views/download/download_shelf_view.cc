// Copyright 2012 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/download/download_shelf_view.h"

#include <stddef.h>

#include <algorithm>
#include <optional>
#include <utility>

#include "base/check.h"
#include "base/containers/adapters.h"
#include "base/time/time.h"
#include "chrome/browser/download/download_ui_model.h"
#include "chrome/browser/themes/theme_properties.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/view_ids.h"
#include "chrome/browser/ui/views/download/download_item_view.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "components/download/public/common/download_item.h"
#include "components/strings/grit/components_strings.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/gfx/animation/animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/image/image_skia_operations.h"
#include "ui/gfx/presentation_feedback.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/cascading_property.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/link.h"
#include "ui/views/controls/webview/webview.h"
#include "ui/views/focus/focus_manager.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"

namespace {

// TODO(pkasting): Replace these with LayoutProvider constants

// Chrome 5: the same as in its download_shelf_view.cc.
// Padding above and below the content.
constexpr int kTopBottomPadding = 2;

// Padding from left edge and first download view.
constexpr int kStartPadding = 2;

// Padding from right edge and close button.
constexpr int kEndPadding = 10;

// Padding between the show all link and close button.
constexpr int kCloseAndLinkPadding = 14;

// Padding between the download views and the arrow in front of the link.
constexpr int kDownloadPadding = 10;

// Padding between the arrow and the show all link.
constexpr int kArrowAndLinkPadding = 4;

// Chrome 66: the same distances with its button.
constexpr int kButtonStartPadding = 4;
constexpr int kButtonEndPadding = 6;
constexpr int kCloseAndButtonPadding = 6;

bool HasButton() {
  return classic::Numbers().download_shelf_has_button;
}

const gfx::ImageSkia& Picture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

}  // namespace

DownloadShelfView::DownloadShelfView(BrowserWindowInterface* browser,
                                     BrowserView* parent)
    : DownloadShelf(browser, browser->GetProfile()),
      AnimationDelegateViews(this),
      parent_(parent) {
  // Start out hidden: the shelf might be created but never shown in some
  // cases, like when installing a theme. See DownloadShelf::AddDownload().
  SetVisible(false);

  arrow_image_ = AddChildView(std::make_unique<views::ImageView>());

  // The old looks have their own text for it, with dots until Chrome 47.
  show_all_view_ = AddChildView(std::make_unique<views::Link>(
      l10n_util::GetStringUTF16(IDS_SHOW_ALL_DOWNLOADS)));
  show_all_view_->SetCallback(base::BindRepeating(
      [](BrowserWindowInterface* browser, const ui::Event&) {
        chrome::ShowDownloads(browser);
      },
      browser));
  show_all_view_->SetForceUnderline(true);
  // Chrome 5 left 1 px around a link for its focus rectangle.
  // At the bottom it's in the font's height, see GetTextHeight() in
  // classic_download_look.cc.
  show_all_view_->SetBorder(
      views::CreateEmptyBorder(gfx::Insets::TLBR(1, 1, 0, 1)));
  show_all_view_->SetAutoColorReadabilityEnabled(false);

  show_all_button_ = AddChildView(std::make_unique<views::MdTextButton>(
      base::BindRepeating(
          [](BrowserWindowInterface* browser) {
            chrome::ShowDownloads(browser);
          },
          browser),
      l10n_util::GetStringUTF16(IDS_SHOW_ALL_DOWNLOADS)));

  close_button_ = AddChildView(std::make_unique<views::ImageButton>(
      base::BindRepeating(&DownloadShelf::Close, base::Unretained(this))));
  close_button_->SetTooltipText(l10n_util::GetStringUTF16(IDS_ACCNAME_CLOSE));

  accessible_alert_ = AddChildView(std::make_unique<views::View>());

  views::ViewAccessibility& accessibility = GetViewAccessibility();
  accessibility.SetName(l10n_util::GetStringUTF16(IDS_ACCNAME_DOWNLOADS_BAR),
                        ax::mojom::NameFrom::kAttribute);
  accessibility.SetRole(ax::mojom::Role::kGroup);

  // Delay 5 seconds if the mouse leaves the shelf by way of entering another
  // window. This is much larger than the normal delay as opening a download is
  // most likely going to trigger a new window to appear over the button. Delay
  // a long time so that the user has a chance to quickly close the other app
  // and return to chrome with the download shelf still open.
  mouse_watcher_.set_notify_on_exit_time(base::Seconds(5));
  SetID(VIEW_ID_DOWNLOAD_SHELF);
  views::SetCascadingColorProviderColor(this, views::kCascadingBackgroundColor,
                                        kColorToolbar);
}

DownloadShelfView::~DownloadShelfView() = default;

bool DownloadShelfView::IsShowing() const {
  return GetVisible() && shelf_animation_.IsShowing();
}

bool DownloadShelfView::IsClosing() const {
  return shelf_animation_.IsClosing();
}

views::View* DownloadShelfView::GetView() {
  return this;
}

gfx::Size DownloadShelfView::CalculatePreferredSize(
    const views::SizeBounds& /*available_size*/) const {
  gfx::Size prefsize(
      HasButton() ? kButtonEndPadding + kButtonStartPadding +
                        kCloseAndButtonPadding
                  : kEndPadding + kStartPadding + kCloseAndLinkPadding +
                        kArrowAndLinkPadding + kDownloadPadding,
      0);

  // Enlarge the preferred size enough to hold various other views side-by-side.
  const auto adjust_size = [&prefsize](views::View* view) {
    const gfx::Size size = view->GetPreferredSize();
    prefsize.Enlarge(size.width(), 0);
    prefsize.set_height(std::max(size.height(), prefsize.height()));
  };
  adjust_size(close_button_);
  if (!HasButton()) {
    adjust_size(arrow_image_);
  }
  adjust_size(GetShowAllView());
  // Add one download view to the preferred size.
  if (!download_views_.empty()) {
    adjust_size(download_views_.front());
  }

  prefsize.Enlarge(0, 2 * kTopBottomPadding);
  return gfx::Tween::SizeValueBetween(shelf_animation_.GetCurrentValue(),
                                      gfx::Size(prefsize.width(), 0), prefsize);
}

void DownloadShelfView::Layout(PassKey) {
  const int start = HasButton() ? kButtonStartPadding : kStartPadding;
  int x = start;
  const gfx::Size arrow_size =
      HasButton() ? gfx::Size() : arrow_image_->GetPreferredSize();
  arrow_image_->SetSize(arrow_size);
  views::View* const show_all = GetShowAllView();
  show_all->SizeToPreferredSize();
  const int end_padding = HasButton() ? kButtonEndPadding : kEndPadding;
  const int close_padding =
      HasButton() ? kCloseAndButtonPadding : kCloseAndLinkPadding;
  const int arrow_padding = HasButton() ? 0 : kArrowAndLinkPadding;
  const int download_padding = HasButton() ? 0 : kDownloadPadding;
  const gfx::Size close_size = close_button_->GetPreferredSize();
  const int download_items_end = std::max(
      0, width() - end_padding - close_size.width() - close_padding -
             show_all->width() - arrow_padding - arrow_size.width() -
             download_padding);
  const bool all_downloads_hidden =
      !download_views_.empty() &&
      (download_views_.back()->GetPreferredSize().width() >
       (download_items_end - x));

  const auto center_y = [height = height()](int item_height) {
    return std::max((height - item_height) / 2, kTopBottomPadding);
  };

  // If none of the download items can be shown, move the link to the left to
  // make it more obvious that there is something to see.
  arrow_image_->SetPosition({all_downloads_hidden
                                 ? start
                                 : download_items_end + download_padding,
                             center_y(arrow_image_->height())});
  show_all->SetPosition({arrow_image_->bounds().right() + arrow_padding,
                         center_y(show_all->height())});
  // Chrome 25: in a maximized window everything up to the screen's corner
  // closes the shelf. The picture stays where it is.
  gfx::Rect close_bounds(
      {show_all->bounds().right() + close_padding,
       center_y(close_size.height())},
      close_size);
  if (GetWidget() && GetWidget()->IsMaximized()) {
    close_bounds.set_size(
        {width() - close_bounds.x(), height() - close_bounds.y()});
  }
  close_button_->SetBoundsRect(close_bounds);

  if (all_downloads_hidden) {
    for (DownloadItemView* view : download_views_) {
      view->SetVisible(false);
    }
    return;
  }

  for (DownloadItemView* view : base::Reversed(download_views_)) {
    gfx::Size view_size = view->GetPreferredSize();
    if (view == download_views_.back()) {
      view_size = gfx::Tween::SizeValueBetween(
          new_item_animation_.GetCurrentValue(),
          gfx::Size(0, view_size.height()), view_size);
    }

    const gfx::Rect bounds({x, center_y(view_size.height())}, view_size);
    view->SetBoundsRect(bounds);
    view->SetVisible(bounds.right() < download_items_end);

    x = bounds.right();
  }
}

void DownloadShelfView::AnimationProgressed(const gfx::Animation* animation) {
  if (animation == &new_item_animation_) {
    InvalidateLayout();
  } else {
    DCHECK_EQ(&shelf_animation_, animation);
    // Force a re-layout of the parent, which will call back into
    // GetPreferredSize(), where we will do our animation. In the case where the
    // animation is hiding, we do a full resize - the fast resizing would
    // otherwise leave blank white areas where the shelf was and where the
    // user's eye is. Thankfully bottom-resizing is a lot faster than
    // top-resizing.
    parent_->ToolbarSizeChanged(shelf_animation_.IsShowing());
  }
}

void DownloadShelfView::AnimationEnded(const gfx::Animation* animation) {
  if (animation != &shelf_animation_) {
    return;
  }

  const bool shown = shelf_animation_.IsShowing();
  parent_->SetDownloadShelfVisible(shown);

  // If the shelf was explicitly closed by the user, there are further steps to
  // take to complete closing.
  if (shown || is_hidden()) {
    return;
  }

  // Remove all completed downloads.
  for (size_t i = 0; i < download_views_.size();) {
    DownloadItemView* const view = download_views_[i];
    DownloadUIModel* const model = view->model();
    if ((model->GetState() == download::DownloadItem::IN_PROGRESS) ||
        model->IsDangerous()) {
      // Treat the item as opened when we close. This way if we get shown again
      // the user need not open this item for the shelf to auto-close.
      model->SetOpened(true);
      ++i;
    } else {
      RemoveDownloadView(view);
    }
  }

  // Make the shelf non-visible.
  //
  // If we had keyboard focus, calling SetVisible(false) will cause keyboard
  // focus to be completely lost. To prevent this, focus the web contents.
  // TODO(crbug.com/41390999): Fix AccessiblePaneView::SetVisible() or
  // FocusManager to make this unnecessary.
  auto* focus_manager = GetFocusManager();
  if (focus_manager && Contains(focus_manager->GetFocusedView())) {
    parent_->GetActiveContentsWebView()->RequestFocus();
  }
  SetVisible(false);
}

void DownloadShelfView::MouseMovedOutOfHost() {
  Close();
}

void DownloadShelfView::AutoClose() {
  if (std::ranges::all_of(download_views_, [](const DownloadItemView* view) {
        return view->model()->GetOpened();
      })) {
    mouse_watcher_.Start(GetWidget()->GetNativeWindow());
  }
}

void DownloadShelfView::RemoveDownloadView(View* view) {
  DCHECK(view);
  const auto i = std::ranges::find(download_views_, view);
  CHECK(i != download_views_.end());
  download_views_.erase(i);
  RemoveChildViewT(view);
  if (download_views_.empty()) {
    Close();
  } else {
    AutoClose();
  }
  InvalidateLayout();
}

void DownloadShelfView::DoShowDownload(
    DownloadUIModel::DownloadUIModelPtr download) {
  mouse_watcher_.Stop();

  const bool was_empty = download_views_.empty();

  // Insert the new view as the first child, so the logical child order matches
  // the visual order.  This ensures that tabbing through downloads happens in
  // the order users would expect.
  auto view = std::make_unique<DownloadItemView>(std::move(download), this,
                                                 accessible_alert_);
  DownloadItemView* download_item_view = AddChildViewAt(std::move(view), 0);
  download_views_.push_back(download_item_view);

  // Max number of download views we'll contain. Any time a view is added and
  // we already have this many download views, one is removed.
  // TODO(pkasting): Maybe this should use a min width instead.
  constexpr size_t kMaxDownloadViews = 15;
  if (download_views_.size() > kMaxDownloadViews) {
    RemoveDownloadView(download_views_.front());
  }

  new_item_animation_.Reset();
  new_item_animation_.SetSlideDuration(
      gfx::Animation::RichAnimationDuration(base::Milliseconds(800)));
  new_item_animation_.Show();

  if (was_empty && !shelf_animation_.is_animating() && GetVisible()) {
    // Force a re-layout of the parent to adjust height of shelf properly.
    parent_->ToolbarSizeChanged(true);
  }
}

void DownloadShelfView::DoOpen() {
  SetVisible(true);
  shelf_animation_.SetSlideDuration(
      gfx::Animation::RichAnimationDuration(base::Milliseconds(120)));
  shelf_animation_.Show();
}

void DownloadShelfView::DoClose() {
  parent_->SetDownloadShelfVisible(false);
  shelf_animation_.SetSlideDuration(
      gfx::Animation::RichAnimationDuration(base::Milliseconds(120)));
  shelf_animation_.Hide();
}

void DownloadShelfView::DoHide() {
  SetVisible(false);
  parent_->ToolbarSizeChanged(false);
  parent_->SetDownloadShelfVisible(false);
}

void DownloadShelfView::DoUnhide() {
  SetVisible(true);
  parent_->ToolbarSizeChanged(true);
  parent_->SetDownloadShelfVisible(true);
}

void DownloadShelfView::OnPaintBorder(gfx::Canvas* canvas) {
  canvas->FillRect(
      gfx::Rect(0, 0, width(), 1),
      GetColorProvider()->GetColor(kColorDownloadShelfContentAreaSeparator));
}

void DownloadShelfView::OnThemeChanged() {
  views::AccessiblePaneView::OnThemeChanged();

  const ui::ColorProvider* cp = GetColorProvider();
  SetBackground(views::CreateSolidBackground(
      cp->GetColor(kColorDownloadShelfBackground)));

  // Here because the look can change while the browser runs.
  arrow_image_->SetVisible(!HasButton());
  show_all_view_->SetVisible(!HasButton());
  show_all_button_->SetVisible(HasButton());

  arrow_image_->SetImage(
      ui::ImageModel::FromImageSkia(Picture(IDR_DOWNLOADS_FAVICON)));
  // Has to be the color itself, a Link ignores color ids.
  show_all_view_->SetEnabledColor(cp->GetColor(kColorDownloadShelfForeground));

  // A black x (or the theme's color), and the picture on it. The same trick as
  // the tabs' close button.
  const auto set_picture = [this](views::Button::ButtonState state,
                                  const gfx::ImageSkia& picture) {
    close_button_->SetImageModel(state, ui::ImageModel::FromImageSkia(picture));
  };
  set_picture(views::Button::STATE_NORMAL,
              gfx::ImageSkiaOperations::CreateSuperimposedImage(
                  gfx::ImageSkiaOperations::CreateButtonBackground(
                      cp->GetColor(kColorTabForegroundActiveFrameActive),
                      Picture(IDR_CLOSE_BAR), Picture(IDR_CLOSE_BAR_MASK)),
                  Picture(IDR_CLOSE_BAR)));
  set_picture(views::Button::STATE_HOVERED, Picture(IDR_CLOSE_BAR_H));
  set_picture(views::Button::STATE_PRESSED, Picture(IDR_CLOSE_BAR_P));
  InvalidateLayout();
}

views::View* DownloadShelfView::GetDefaultFocusableChild() {
  return download_views_.empty()
             ? GetShowAllView()
             : static_cast<views::View*>(download_views_.back());
}

views::View* DownloadShelfView::GetShowAllView() const {
  if (HasButton()) {
    return show_all_button_;
  }
  return show_all_view_;
}

DownloadItemView* DownloadShelfView::GetViewOfLastDownloadItemForTesting() {
  return download_views_.empty() ? nullptr : download_views_.back();
}

BEGIN_METADATA(DownloadShelfView)
END_METADATA
