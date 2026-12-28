// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/classic_options/options_window.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/observer_list.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/views/classic_options/options_controls.h"
#include "chrome/browser/ui/views/classic_options/options_pages.h"
#include "chrome/browser/ui/views/classic_options/options_settings.h"
#include "chrome/grit/generated_resources.h"
#include "components/constrained_window/modal_dialog_host_property.h"
#include "components/web_modal/modal_dialog_host.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/aura/window.h"
#include "ui/base/base_window.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/events/event.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/text_utils.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/focus_ring.h"
#include "ui/views/view.h"
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget.h"
#include "ui/views/window/dialog_client_view.h"
#include "ui/views/window/dialog_delegate.h"

#if BUILDFLAG(IS_WIN)
#include <windows.h>

#include <vssym32.h>

#include "ui/views/win/classic_theme_part.h"
#endif

namespace classic_options {

namespace {

// All measured in a picture of the real window.
constexpr gfx::Size kContentsSize(588, 540);
constexpr gfx::Rect kTabsBounds(7, 7, 574, 532);
constexpr auto kButtonRowInsets = gfx::Insets::TLBR(0, 7, 6, 7);
constexpr int kTabHeight = 22;
constexpr int kTabPadding = 15;

// Chrome 5 remembered it for good, we do until the browser closes.
size_t g_last_tab = 0;

// One of Windows' tabs. The selected one is bigger and lies over the others.
class TabButton : public views::Button {
  METADATA_HEADER(TabButton, views::Button)

 public:
  TabButton(base::RepeatingClosure select,
            base::RepeatingCallback<void(int)> move,
            const std::u16string& title)
      : views::Button(select), move_(std::move(move)), title_(title) {
    GetViewAccessibility().SetRole(ax::mojom::Role::kTab);
    GetViewAccessibility().SetName(title);
    // Windows' dots instead, see below.
    views::FocusRing::Get(this)->SetHasFocusPredicate(
        base::BindRepeating([](const views::View*) { return false; }));
  }

  int GetTextWidth() const {
    return gfx::GetStringWidth(title_, gfx::FontList());
  }

  void SetSelected(bool selected) {
    selected_ = selected;
    GetViewAccessibility().SetIsSelected(selected);
    // Tab goes to the open one, the arrows to the others.
    SetFocusBehavior(selected ? FocusBehavior::ALWAYS : FocusBehavior::NEVER);
    SchedulePaint();
  }

  // views::Button:
  void StateChanged(ButtonState old_state) override { SchedulePaint(); }
  void OnFocus() override {
    views::Button::OnFocus();
    SchedulePaint();
  }
  void OnBlur() override {
    views::Button::OnBlur();
    SchedulePaint();
  }
  bool OnKeyPressed(const ui::KeyEvent& event) override {
    if (event.key_code() == ui::VKEY_LEFT ||
        event.key_code() == ui::VKEY_RIGHT) {
      move_.Run(event.key_code() == ui::VKEY_RIGHT ? 1 : -1);
      return true;
    }
    return views::Button::OnKeyPressed(event);
  }
  void PaintButtonContents(gfx::Canvas* canvas) override {
#if BUILDFLAG(IS_WIN)
    const int state =
        selected_ ? TIS_SELECTED
        : GetState() == STATE_HOVERED || GetState() == STATE_PRESSED
            ? TIS_HOT
            : TIS_NORMAL;
    views::PaintClassicThemePart(canvas, GetLocalBounds(), L"Tab", TABP_TABITEM,
                                 state);
    if (selected_ && HasFocus()) {
      gfx::Rect dots = GetLocalBounds();
      dots.Inset(3);
      views::PaintClassicFocusRect(canvas, dots);
    }
#endif
    canvas->DrawStringRectWithFlags(title_, gfx::FontList(), SK_ColorBLACK,
                                    GetLocalBounds(),
                                    gfx::Canvas::TEXT_ALIGN_CENTER);
  }

 private:
  base::RepeatingCallback<void(int)> move_;
  const std::u16string title_;
  bool selected_ = false;
};

BEGIN_METADATA(TabButton)
END_METADATA

// SysTabControl32: the tabs and the white page below them.
class TabsView : public views::View {
  METADATA_HEADER(TabsView, views::View)

 public:
  TabsView() = default;

  void AddPage(int title_id, std::unique_ptr<views::View> page) {
    const size_t index = tabs_.size();
    pages_.push_back(AddChildView(std::move(page)));
    tabs_.push_back(AddChildView(std::make_unique<TabButton>(
        base::BindRepeating(&TabsView::Select, base::Unretained(this), index),
        base::BindRepeating(&TabsView::Move, base::Unretained(this)),
        l10n_util::GetStringUTF16(title_id))));
  }

  void Select(size_t index) {
    selected_ = index;
    g_last_tab = index;
    for (size_t i = 0; i < tabs_.size(); ++i) {
      tabs_[i]->SetSelected(i == index);
      pages_[i]->SetVisible(i == index);
    }
    // Over its neighbours.
    ReorderChildView(tabs_[index], children().size());
    InvalidateLayout();
  }

  void Move(int by) {
    const int next = static_cast<int>(selected_) + by;
    if (next >= 0 && next < static_cast<int>(tabs_.size())) {
      Select(next);
      tabs_[next]->RequestFocus();
    }
  }

  int GetExtraWidth() const {
    int extra = 0;
    for (views::View* page : pages_) {
      if (const auto* const fixed = views::AsViewClass<FixedPage>(page)) {
        extra = std::max(extra, fixed->GetExtraWidth());
      }
    }
    return extra;
  }

  views::View* GetSelectedTab() { return tabs_[selected_]; }

  // views::View:
  void Layout(PassKey) override {
    int x = 2;
    for (size_t i = 0; i < tabs_.size(); ++i) {
      const int tab_width = tabs_[i]->GetTextWidth() + kTabPadding;
      gfx::Rect bounds(x, 2, tab_width, kTabHeight - 2);
      if (i == selected_) {
        bounds.Outset(gfx::Outsets::TLBR(2, 2, 1, 2));
      }
      tabs_[i]->SetBoundsRect(bounds);
      x += tab_width;
    }
    for (views::View* page : pages_) {
      page->SetBounds(0, kTabHeight, width(), height() - kTabHeight);
    }
  }
  void OnPaint(gfx::Canvas* canvas) override {
#if BUILDFLAG(IS_WIN)
    views::PaintClassicThemePart(
        canvas, gfx::Rect(0, kTabHeight, width(), height() - kTabHeight),
        L"Tab", TABP_PANE, 0);
#endif
  }

 private:
  std::vector<raw_ptr<TabButton>> tabs_;
  std::vector<raw_ptr<views::View>> pages_;
  size_t selected_ = 0;
};

BEGIN_METADATA(TabsView)
END_METADATA

class ContentsView : public views::View {
  METADATA_HEADER(ContentsView, views::View)

 public:
  explicit ContentsView(BrowserWindowInterface* browser)
      // Always of the normal profile, also from an incognito window.
      : settings_(browser->GetProfile()->GetOriginalProfile()) {
    tabs_ = AddChildView(std::make_unique<TabsView>());
    tabs_->AddPage(IDS_CLASSIC_OPTIONS_BASICS,
                   CreateBasicsPage(settings_, browser));
    tabs_->AddPage(IDS_CLASSIC_OPTIONS_PERSONAL_STUFF,
                   CreatePersonalStuffPage(settings_, browser));
    tabs_->AddPage(IDS_CLASSIC_OPTIONS_UNDER_THE_HOOD,
                   CreateUnderTheHoodPage(settings_, browser));
    tabs_->Select(g_last_tab);
  }
  ~ContentsView() override {
    // The pages use the settings.
    tabs_ = nullptr;
    RemoveAllChildViews();
  }

  views::View* GetSelectedTab() { return tabs_->GetSelectedTab(); }

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(kContentsSize.width() + tabs_->GetExtraWidth(),
                     kContentsSize.height());
  }
  void Layout(PassKey) override {
    gfx::Rect bounds = kTabsBounds;
    bounds.set_width(width() - (kContentsSize.width() - bounds.width()));
    tabs_->SetBoundsRect(bounds);
  }

 private:
  Settings settings_;
  raw_ptr<TabsView> tabs_;
};

BEGIN_METADATA(ContentsView)
END_METADATA

views::Widget* g_window = nullptr;

// Without a host, the dialogs of this window (like "Add page") would keep the
// size from before they knew their text.
class DialogHost : public web_modal::ModalDialogHost {
 public:
  explicit DialogHost(views::Widget* window) : window_(window) {}
  ~DialogHost() override {
    observers_.Notify(&web_modal::ModalDialogHostObserver::OnHostDestroying);
  }

  // web_modal::ModalDialogHost:
  gfx::NativeView GetHostView() const override {
    return window_->GetNativeView();
  }
  gfx::Point GetDialogPosition(const gfx::Size& size) override {
    const gfx::Size space = window_->GetClientAreaBoundsInScreen().size();
    return gfx::Point((space.width() - size.width()) / 2,
                      (space.height() - size.height()) / 2);
  }
  void AddObserver(web_modal::ModalDialogHostObserver* observer) override {
    observers_.AddObserver(observer);
  }
  void RemoveObserver(web_modal::ModalDialogHostObserver* observer) override {
    observers_.RemoveObserver(observer);
  }

 private:
  const raw_ptr<views::Widget> window_;
  base::ObserverList<web_modal::ModalDialogHostObserver> observers_;
};

}  // namespace

}  // namespace classic_options

// Not in a namespace, for WidgetDelegate's list of friends.
class ClassicOptionsWindow : public views::DialogDelegate {
 public:
  explicit ClassicOptionsWindow(BrowserWindowInterface* browser) {
    SetOwnedByWidget(OwnedByWidgetPassKey());
    SetTitle(IDS_CLASSIC_OPTIONS_TITLE);
    SetShowIcon(true);
    set_margins(gfx::Insets());
    SetButtons(static_cast<int>(ui::mojom::DialogButton::kCancel));
    SetDefaultButton(static_cast<int>(ui::mojom::DialogButton::kCancel));
    SetButtonLabel(ui::mojom::DialogButton::kCancel,
                   l10n_util::GetStringUTF16(IDS_CLASSIC_PAGE_INFO_CLOSE));

    auto contents = std::make_unique<classic_options::ContentsView>(browser);
    SetInitiallyFocusedView(contents->GetSelectedTab());
    SetContentsView(std::move(contents));
  }
  ~ClassicOptionsWindow() override { classic_options::g_window = nullptr; }

  // views::DialogDelegate:
  void OnWidgetInitialized() override {
    views::DialogDelegate::OnWidgetInitialized();
    dialog_host_ = std::make_unique<classic_options::DialogHost>(GetWidget());
    GetWidget()->GetNativeWindow()->SetProperty(
        constrained_window::kModalDialogHostKey,
        static_cast<web_modal::ModalDialogHost*>(dialog_host_.get()));
    if (GetDialogClientView()) {
      GetDialogClientView()->SetButtonRowInsets(
          classic_options::kButtonRowInsets);
    }
  }
  void WindowClosing() override {
    // While there still is a window.
    GetWidget()->GetNativeWindow()->ClearProperty(
        constrained_window::kModalDialogHostKey);
    dialog_host_.reset();
    views::DialogDelegate::WindowClosing();
  }

 private:
  std::unique_ptr<classic_options::DialogHost> dialog_host_;
};

namespace classic_options {

bool ShowWindow(BrowserWindowInterface* browser) {
  if (!classic::Numbers().options_is_window || !browser->GetWindow()) {
    return false;
  }
  if (g_window) {
    g_window->Activate();
    return true;
  }
  // Belongs to the browser window, so that it can't outlive the profile.
  g_window = views::DialogDelegate::CreateDialogWidget(
      new ClassicOptionsWindow(browser), gfx::NativeWindow(),
      browser->GetWindow()->GetNativeWindow());
  // In the middle of the browser window.
  gfx::Rect bounds = g_window->GetWindowBoundsInScreen();
  const gfx::Rect around = browser->GetWindow()->GetBounds();
  bounds.set_origin(
      gfx::Point(around.x() + (around.width() - bounds.width()) / 2,
                 around.y() + (around.height() - bounds.height()) / 2));
  g_window->SetBoundsConstrained(bounds);
  g_window->Show();
  return true;
}

void CloseWindow() {
  if (g_window) {
    g_window->Close();
  }
}

}  // namespace classic_options
