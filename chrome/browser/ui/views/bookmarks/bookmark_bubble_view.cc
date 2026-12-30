// Copyright 2012 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Chrome 5's bubble for a bookmark. 156's version of this file was a list of
// fields that 156 turns into a dialog (ui::DialogModel), with a picture of the
// page, price tracking and a few ads for other features. To read that one:
//   git show 156.0.8078.159:chrome/browser/ui/views/bookmarks/bookmark_bubble_view.cc
// What it did to the bookmark is still here, the functions have the same names.

#include "chrome/browser/ui/views/bookmarks/bookmark_bubble_view.h"

#include <memory>
#include <utility>
#include <vector>

#include "base/callback_list.h"
#include "base/check_deref.h"
#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/raw_ref.h"
#include "base/metrics/user_metrics.h"
#include "base/task/sequenced_task_runner.h"
#include "chrome/browser/bookmarks/bookmark_model_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/actions/chrome_action_id.h"
#include "chrome/browser/ui/bookmarks/bookmark_editor.h"
#include "chrome/browser/ui/bookmarks/recently_used_folders_combo_model.h"
#include "chrome/browser/ui/browser_actions.h"
#include "chrome/browser/ui/browser_element_identifiers.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/views/bookmarks/bookmark_bar_view.h"
#include "chrome/browser/ui/views/bookmarks/classic_bubble_border.h"
#include "chrome/browser/ui/views/controls/classic_native_controls.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/grit/generated_resources.h"
#include "components/bookmarks/browser/bookmark_model.h"
#include "components/bookmarks/common/bookmark_metrics.h"
#include "components/strings/grit/components_strings.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "ui/actions/actions.h"
#include "ui/base/accelerators/accelerator.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/font_list.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/bubble/bubble_frame_view.h"
#include "ui/views/bubble/classic_bubble_border.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/link.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/layout/table_layout.h"
#include "ui/views/view_class_properties.h"

using base::UserMetricsAction;
using bookmarks::BookmarkModel;
using bookmarks::BookmarkNode;

views::BubbleDialogDelegate* BookmarkBubbleView::bookmark_bubble_ = nullptr;

DEFINE_ELEMENT_IDENTIFIER_VALUE(kBookmarkBubbleOkButtonId);
DEFINE_ELEMENT_IDENTIFIER_VALUE(kBookmarkFolderFieldId);
DEFINE_ELEMENT_IDENTIFIER_VALUE(kBookmarkNameFieldId);
DEFINE_ELEMENT_IDENTIFIER_VALUE(kBookmarkSecondaryButtonId);
DEFINE_ELEMENT_IDENTIFIER_VALUE(kBookmarkBubbleFrameViewId);

namespace {

constexpr SkColor kFlatTextColor = SkColorSetRGB(0x33, 0x33, 0x33);
constexpr SkColor kTitleColor = SkColorSetRGB(6, 45, 117);

// Chrome 5: views/standard_layout.h
constexpr int kRelatedControlHorizontalSpacing = 8;
constexpr int kRelatedControlSmallVerticalSpacing = 4;
constexpr int kUnrelatedControlHorizontalSpacing = 12;
constexpr int kRelatedButtonHSpacing = 6;

// "Minimum width for the fields - they will push out the size of the bubble if
// necessary."
constexpr int kMinimumFieldSize = 180;

actions::ActionItem& GetBookmarkActionItem(BrowserWindowInterface* browser) {
  actions::ActionItem* const action_item =
      actions::ActionManager::Get().FindAction(
          kActionBookmarkThisTab,
          BrowserActions::From(browser)->root_action_item());
  CHECK(action_item);
  return *action_item;
}

BookmarkBarView* GetBookmarkBar(BrowserWindowInterface* browser) {
  BrowserView* const browser_view =
      BrowserView::GetBrowserViewForBrowser(browser);
  return browser_view ? browser_view->bookmark_bar() : nullptr;
}

// What's in the bubble. It only passes keys on, the rest is below.
class BookmarkBubbleContents : public views::View {
  METADATA_HEADER(BookmarkBubbleContents, views::View)

 public:
  explicit BookmarkBubbleContents(
      base::RepeatingCallback<void(ui::KeyboardCode)> on_key)
      : on_key_(std::move(on_key)) {
    AddAccelerator(ui::Accelerator(ui::VKEY_RETURN, ui::EF_NONE));
    AddAccelerator(ui::Accelerator(ui::VKEY_ESCAPE, ui::EF_NONE));
  }

  // views::View:
  bool AcceleratorPressed(const ui::Accelerator& accelerator) override {
    on_key_.Run(accelerator.key_code());
    return true;
  }

 private:
  const base::RepeatingCallback<void(ui::KeyboardCode)> on_key_;
};

BEGIN_METADATA(BookmarkBubbleContents)
END_METADATA

}  // namespace

class BookmarkBubbleView::BookmarkBubbleDelegate
    : public views::BubbleDialogDelegate {
 public:
  BookmarkBubbleDelegate(views::BubbleAnchor anchor,
                         views::BubbleBorder::Arrow arrow,
                         BrowserWindowInterface* browser,
                         tabs::TabInterface& tab,
                         const GURL& url,
                         bool newly_bookmarked)
      : BubbleDialogDelegate(anchor, arrow),
        browser_(browser),
        url_(url),
        newly_bookmarked_(newly_bookmarked),
        action_item_(GetBookmarkActionItem(browser)) {
    // The bubble has its own buttons, which don't look like 156's.
    SetButtons(static_cast<int>(ui::mojom::DialogButton::kNone));
    // Between the frame and what's in it. Chrome 5: BorderContents.
    // Chrome 47 had more room and no arrow.
    set_margins(is_newer_  ? gfx::Insets(16)
                : is_flat_ ? gfx::Insets::TLBR(15, 20, 21, 20)
                           : gfx::Insets::TLBR(6, 6, 9, 6));
    SetBackgroundColor(is_flat_ && !is_newer_ ? SkColorSetRGB(0xFB, 0xFB, 0xFB)
                                              : SK_ColorWHITE);
    if (is_newer_) {
      // Chrome 66: like the other bubbles.
      SetTitle(GetTitleText());
      SetShowTitle(true);
      SetShowCloseButton(true);
      set_margins(gfx::Insets::TLBR(14, 16, 16, 16));
    }
    SetHighlightedElement(kBookmarkStarViewElementId);
    SetAccessibleTitle(GetTitleText());
    RegisterWindowClosingCallback(base::BindOnce(
        &BookmarkBubbleDelegate::OnWindowClosing, base::Unretained(this)));

    // Tells the rest of 156 that the star has a bubble.
    action_item_->SetIsShowingBubble(true);
    tab_subscriptions_.push_back(tab.RegisterWillDetach(base::BindRepeating(
        &BookmarkBubbleDelegate::OnTabWillDetach, base::Unretained(this))));
    tab_subscriptions_.push_back(tab.RegisterWillDeactivate(base::BindRepeating(
        &BookmarkBubbleDelegate::OnTabWillDeactivate, base::Unretained(this))));

    SetContentsView(CreateContents());
    SetInitiallyFocusedView(title_tf_);
  }
  ~BookmarkBubbleDelegate() override = default;

  // views::BubbleDialogDelegate:
  std::unique_ptr<views::FrameView> CreateFrameView(
      views::Widget* widget) override {
    auto frame = BubbleDialogDelegate::CreateFrameView(widget);
    if (is_flat_) {
      if (!classic::Numbers().star_bubble_has_arrow) {
        auto border =
            std::make_unique<views::ClassicBubbleBorder>(this->arrow());
        border->set_background_color(background_color());
        border->set_has_no_arrow();
        static_cast<views::BubbleFrameView*>(frame.get())
            ->SetBubbleBorder(std::move(border));
      }
      return frame;
    }
    auto border = std::make_unique<ClassicBubbleBorder>(this->arrow());
    border->set_background_color(background_color());
    static_cast<views::BubbleFrameView*>(frame.get())
        ->SetBubbleBorder(std::move(border));
    return frame;
  }

  void OnKey(ui::KeyboardCode key) {
    if (key == ui::VKEY_ESCAPE) {
      // Never mind: a bookmark that was only just added goes away again, an old
      // one stays as it was.
      apply_edits_ = false;
      remove_bookmark_ = newly_bookmarked_;
      CloseBubble();
      return;
    }
    // Enter presses "Done", from wherever you are, except on "Edit...".
    if (edit_button_->HasFocus()) {
      OnEditButton();
    } else {
      CloseBubble();
    }
  }

  // Selects the whole name, so you can type another one right away.
  void BubbleShown() {
    title_tf_->SelectAll(false);
    if (BookmarkBarView* const bar = GetBookmarkBar(browser_)) {
      if (const BookmarkNode* const node = GetNode()) {
        bar->StartThrobbing(node);
      }
    }
  }

 private:
  // Chrome 5: BookmarkBubbleView::Init().
  std::unique_ptr<views::View> CreateContents() {
    auto contents = std::make_unique<BookmarkBubbleContents>(base::BindRepeating(
        &BookmarkBubbleDelegate::OnKey, base::Unretained(this)));
    BookmarkModel* const model = GetModel();
    const BookmarkNode* const node = GetNode();

    auto* const layout =
        contents->SetLayoutManager(std::make_unique<views::BoxLayout>(
            views::BoxLayout::Orientation::kVertical, gfx::Insets(),
            is_newer_  ? 24
            : is_flat_ ? 11
                       : kRelatedControlSmallVerticalSpacing));
    layout->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kStretch);

    // "Bookmark Added!"                                              Remove
    auto* const title_row = contents->AddChildView(std::make_unique<views::View>());
    title_row->SetLayoutManager(std::make_unique<views::TableLayout>())
        ->AddColumn(views::LayoutAlignment::kStart,
                    views::LayoutAlignment::kCenter,
                    views::TableLayout::kFixedSize,
                    views::TableLayout::ColumnSize::kUsePreferred, 0, 0)
        .AddPaddingColumn(1, kUnrelatedControlHorizontalSpacing)
        .AddColumn(views::LayoutAlignment::kEnd,
                   views::LayoutAlignment::kCenter,
                   views::TableLayout::kFixedSize,
                   views::TableLayout::ColumnSize::kUsePreferred, 0, 0)
        .AddRows(1, views::TableLayout::kFixedSize);
    auto* const title =
        title_row->AddChildView(std::make_unique<views::Label>(GetTitleText()));
    // Chrome 5: ResourceBundle::MediumFont, 3 px bigger than the normal one.
    title->SetFontList(title->font_list().DeriveWithSizeDelta(3));
    title->SetEnabledColor(is_flat_ ? kFlatTextColor : kTitleColor);
    title->SetAutoColorReadabilityEnabled(false);
    title_row->SetVisible(!is_newer_);
    if (!is_flat_) {
      auto* const remove =
          title_row->AddChildView(std::make_unique<views::Link>(
              l10n_util::GetStringUTF16(IDS_CLASSIC_BOOKMARK_BUBBLE_REMOVE)));
      remove->SetCallback(base::BindRepeating(
          &BookmarkBubbleDelegate::HandleRemoveLink, base::Unretained(this)));
      remove->SetForceUnderline(true);
      remove->SetProperty(views::kElementIdentifierKey,
                          kBookmarkSecondaryButtonId);
    }

    // Name:   [                                                           ]
    // Folder: [                                                           ]
    const int row_height = is_newer_ ? 28 : is_flat_ ? 24 : 0;  // 0: as high as what's in it.
    auto* const fields = contents->AddChildView(std::make_unique<views::View>());
    fields->SetLayoutManager(std::make_unique<views::TableLayout>())
        ->AddColumn(views::LayoutAlignment::kStart,
                    views::LayoutAlignment::kCenter,
                    views::TableLayout::kFixedSize,
                    views::TableLayout::ColumnSize::kUsePreferred, 0, 0)
        .AddPaddingColumn(views::TableLayout::kFixedSize,
                          is_newer_  ? 16
                          : is_flat_ ? 10
                                     : kRelatedControlHorizontalSpacing)
        .AddColumn(views::LayoutAlignment::kStretch,
                   is_flat_ ? views::LayoutAlignment::kStretch
                            : views::LayoutAlignment::kCenter,
                   1, views::TableLayout::ColumnSize::kUsePreferred, 0,
                   is_flat_ ? 238 : kMinimumFieldSize)
        .AddRows(1, views::TableLayout::kFixedSize, row_height)
        .AddPaddingRow(views::TableLayout::kFixedSize,
                       is_flat_ ? 12 : kRelatedControlSmallVerticalSpacing)
        .AddRows(1, views::TableLayout::kFixedSize, row_height);

    auto* const name_label = fields->AddChildView(MakeLabel(
        l10n_util::GetStringUTF16(IDS_CLASSIC_BOOKMARK_BUBBLE_NAME)));
    title_tf_ = fields->AddChildView(std::make_unique<views::Textfield>());
    MakeClassicTextfield(title_tf_);
    title_tf_->SetText(node ? node->GetTitle() : std::u16string());
    title_tf_->GetViewAccessibility().SetName(*name_label);
    title_tf_->SetProperty(views::kElementIdentifierKey, kBookmarkNameFieldId);

    auto* const folder_label = fields->AddChildView(MakeLabel(
        l10n_util::GetStringUTF16(IDS_CLASSIC_BOOKMARK_BUBBLE_FOLDER)));
    // The folders used last, the two that are always there, and "Choose another
    // folder...".
    parent_combobox_ =
        fields->AddChildView(std::make_unique<ClassicNativeCombobox>(
            std::make_unique<RecentlyUsedFoldersComboModel>(model, node)));
    parent_combobox_->SetCallback(base::BindRepeating(
        &BookmarkBubbleDelegate::OnFolderChosen, base::Unretained(this)));
    parent_combobox_->GetViewAccessibility().SetName(*folder_label);
    parent_combobox_->SetProperty(views::kElementIdentifierKey,
                                  kBookmarkFolderFieldId);

    //                                                   [Edit...] [  Done  ]
    auto* const buttons = contents->AddChildView(std::make_unique<views::View>());
    // "We subtract 2 to account for the natural button padding, and to bring
    // the separation visually in line with the row separation height."
    buttons
        ->SetLayoutManager(std::make_unique<views::BoxLayout>(
            views::BoxLayout::Orientation::kHorizontal, gfx::Insets(),
            kRelatedButtonHSpacing - 2))
        ->set_main_axis_alignment(views::BoxLayout::MainAxisAlignment::kEnd);
    if (is_flat_) {
      //                             [Remove]      [Edit...] [Done]
      auto* const remove =
          buttons->AddChildView(std::make_unique<ClassicNativeButton>(
              base::BindRepeating(&BookmarkBubbleDelegate::HandleRemoveLink,
                                  base::Unretained(this)),
              l10n_util::GetStringUTF16(IDS_CLASSIC_BOOKMARK_BUBBLE_REMOVE)));
      remove->SetProperty(views::kElementIdentifierKey,
                          kBookmarkSecondaryButtonId);
      remove->SetProperty(views::kMarginsKey, gfx::Insets::TLBR(0, 0, 0, 14));
    }
    edit_button_ = buttons->AddChildView(std::make_unique<ClassicNativeButton>(
        base::BindRepeating(&BookmarkBubbleDelegate::OnEditButton,
                            base::Unretained(this)),
        l10n_util::GetStringUTF16(IDS_CLASSIC_BOOKMARK_BUBBLE_EDIT)));
    auto* const close_button =
        buttons->AddChildView(std::make_unique<ClassicNativeButton>(
            base::BindRepeating(&BookmarkBubbleDelegate::CloseBubble,
                                base::Unretained(this)),
            l10n_util::GetStringUTF16(IDS_DONE), /*is_default=*/true));
    close_button->SetProperty(views::kElementIdentifierKey,
                              kBookmarkBubbleOkButtonId);
    if (is_newer_) {
      // [More...]                                   [ Done ] [Remove]
      buttons->ReorderChildView(edit_button_, 0);
      buttons->ReorderChildView(close_button, 1);
      auto* const row =
          static_cast<views::BoxLayout*>(buttons->GetLayoutManager());
      row->set_between_child_spacing(8);
      views::View* const gap =
          buttons->AddChildViewAt(std::make_unique<views::View>(), 1);
      row->SetFlexForView(gap, 1);
      for (views::View* const button : buttons->children()) {
        button->ClearProperty(views::kMarginsKey);
        if (button != gap) {
          auto* const native = static_cast<ClassicNativeButton*>(button);
          native->SetIgnoreMinimumSize();
          native->SetMinSize(gfx::Size(77, 28));
        }
      }
    } else if (is_flat_) {
      for (views::View* const button : buttons->children()) {
        auto* const native = static_cast<ClassicNativeButton*>(button);
        native->SetIgnoreMinimumSize();
        native->SetMinSize(gfx::Size(68, 30));
      }
    }

    return contents;
  }

  std::unique_ptr<views::Label> MakeLabel(const std::u16string& text) const {
    auto label = std::make_unique<views::Label>(text);
    label->SetEnabledColor(is_newer_ ? SkColorSetRGB(0x21, 0x21, 0x21)
                                     : SK_ColorBLACK);
    return label;
  }

  // Chrome 47's layout.
  const bool is_flat_ = classic::Numbers().dialogs_are_flat;
  // Chrome 66's.
  const bool is_newer_ = classic::Numbers().bubble_style >= 66;

  std::u16string GetTitleText() const {
    return l10n_util::GetStringUTF16(
        newly_bookmarked_ ? IDS_CLASSIC_BOOKMARK_BUBBLE_ADDED
                          : IDS_CLASSIC_BOOKMARK_BUBBLE_EXISTING);
  }

  BookmarkModel* GetModel() const {
    return BookmarkModelFactory::GetForBrowserContext(browser_->GetProfile());
  }

  // The bookmark. It's looked up every time because something else (another
  // window, sync) could have deleted it in the meantime.
  const BookmarkNode* GetNode() const {
    return GetModel()->GetMostRecentlyAddedUserNodeForURL(url_);
  }

  void HandleRemoveLink() {
    base::RecordAction(UserMetricsAction("BookmarkBubble_Unstar"));
    remove_bookmark_ = true;
    apply_edits_ = false;
    CloseBubble();
  }

  void OnEditButton() {
    base::RecordAction(UserMetricsAction("BookmarkBubble_Edit"));
    ShowEditor();
  }

  void OnFolderChosen() {
    // The last one is "Choose another folder...".
    if (*parent_combobox_->GetSelectedIndex() + 1 ==
        parent_combobox_->GetModel()->GetItemCount()) {
      base::RecordAction(UserMetricsAction("BookmarkBubble_EditFromCombobox"));
      ShowEditor();
    }
  }

  void ShowEditor() {
    // "Commit any edits now."
    ApplyEdits();

    const BookmarkNode* const node = GetNode();
    Profile* const profile = browser_->GetProfile();
    // The editor belongs to the browser's window, this one is about to go.
    const gfx::NativeWindow parent =
        anchor_widget() ? anchor_widget()->GetNativeWindow()
                        : gfx::NativeWindow();
    CloseBubble();
    if (node && parent) {
      BookmarkEditor::Show(parent, profile,
                           BookmarkEditor::EditDetails::EditNode(node),
                           BookmarkEditor::SHOW_TREE);
    }
  }

  // Takes over the name and the folder. There is no "Cancel": any way of
  // closing the bubble except Escape and "Remove" ends up here.
  void ApplyEdits() {
    // "Set this to make sure we don't attempt to apply edits again."
    apply_edits_ = false;

    const BookmarkNode* const node = GetNode();
    if (!node) {
      return;
    }
    const std::u16string new_title(title_tf_->GetText());
    if (new_title != node->GetTitle()) {
      GetModel()->SetTitle(node, new_title,
                           bookmarks::metrics::BookmarkEditSource::kUser);
      base::RecordAction(
          UserMetricsAction("BookmarkBubble_ChangeTitleInBubble"));
    }
    if (const auto index = parent_combobox_->GetSelectedIndex()) {
      static_cast<RecentlyUsedFoldersComboModel*>(parent_combobox_->GetModel())
          ->MaybeChangeParent(node, *index);
    }
  }

  void OnWindowClosing() {
    if (BookmarkBarView* const bar = GetBookmarkBar(browser_)) {
      bar->StopThrobbing(/*immediate=*/false);
    }
    if (apply_edits_) {
      ApplyEdits();
    } else if (remove_bookmark_) {
      if (const BookmarkNode* const node = GetNode()) {
        GetModel()->Remove(node, bookmarks::metrics::BookmarkEditSource::kUser,
                           FROM_HERE);
      }
    }
    action_item_->SetIsShowingBubble(false);
    bookmark_bubble_ = nullptr;
    // The tab can stay much longer than the bubble.
    tab_subscriptions_.clear();
    // Nobody else owns this. The window is about to say that it is done with
    // it, later than now but before the next task.
    base::SequencedTaskRunner::GetCurrentDefault()->DeleteSoon(FROM_HERE, this);
  }

  void OnTabWillDetach(tabs::TabInterface* tab,
                       tabs::TabInterface::DetachReason reason) {
    CloseBubble();
  }

  void OnTabWillDeactivate(tabs::TabInterface* tab) { CloseBubble(); }

  void CloseBubble() {
    if (views::Widget* const widget = GetWidget()) {
      widget->Close();
    }
  }

  const raw_ptr<BrowserWindowInterface> browser_;
  const GURL url_;
  // The star was just clicked, this isn't a second look at an old bookmark.
  const bool newly_bookmarked_;

  // What to do when the bubble closes.
  bool apply_edits_ = true;
  bool remove_bookmark_ = false;

  raw_ptr<views::Textfield> title_tf_ = nullptr;
  raw_ptr<views::Combobox> parent_combobox_ = nullptr;
  raw_ptr<views::View> edit_button_ = nullptr;

  const raw_ref<actions::ActionItem> action_item_;
  // Keeps the bubble from outliving the tab it was opened for.
  std::vector<base::CallbackListSubscription> tab_subscriptions_;
};

// static
void BookmarkBubbleView::ShowBubble(
    views::BubbleAnchor bubble_anchor,
    content::WebContents* web_contents,
    page_actions::PageActionViewInterface* highlighted_button,
    BrowserWindowInterface* browser,
    const GURL& url,
    bool already_bookmarked,
    views::BubbleBorder::Arrow arrow) {
  if (bookmark_bubble_) {
    return;
  }
  CHECK(web_contents);
  tabs::TabInterface& tab =
      CHECK_DEREF(tabs::TabInterface::GetFromContents(web_contents));

  auto bubble = std::make_unique<BookmarkBubbleDelegate>(
      bubble_anchor, arrow, browser, tab, url,
      /*newly_bookmarked=*/!already_bookmarked);
  BookmarkBubbleDelegate* const bubble_ptr = bubble.get();
  bookmark_bubble_ = bubble_ptr;
  views::BubbleDialogDelegate::CreateBubbleDeprecated(
      std::move(bubble), views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET)
      ->Show();
  bubble_ptr->BubbleShown();

  bookmark_bubble_->GetBubbleFrameView()->SetProperty(
      views::kElementIdentifierKey, kBookmarkBubbleFrameViewId);
}

// static
void BookmarkBubbleView::Hide() {
  if (bookmark_bubble_) {
    bookmark_bubble_->GetWidget()->Close();
  }
}
