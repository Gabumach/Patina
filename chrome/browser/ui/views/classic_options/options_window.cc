// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/classic_options/options_window.h"

#include <algorithm>
#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/observer_list.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/views/classic_options/options_controls.h"
#include "chrome/browser/ui/views/classic_options/options_pages.h"
#include "chrome/browser/ui/views/classic_options/options_settings.h"
#include "chrome/browser/ui/views/controls/classic_tabs.h"
#include "chrome/grit/generated_resources.h"
#include "components/constrained_window/modal_dialog_host_property.h"
#include "components/web_modal/modal_dialog_host.h"
#include "ui/aura/window.h"
#include "ui/base/base_window.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/views/view.h"
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget.h"
#include "ui/views/window/dialog_client_view.h"
#include "ui/views/window/dialog_delegate.h"

namespace classic_options {

namespace {

// All measured in a picture of the real window.
constexpr gfx::Size kContentsSize(588, 540);
constexpr gfx::Rect kTabsBounds(7, 7, 574, 532);
constexpr auto kButtonRowInsets = gfx::Insets::TLBR(0, 7, 6, 7);

// Chrome 5 remembered it for good, we do until the browser closes.
size_t g_last_tab = 0;

class ContentsView : public views::View {
  METADATA_HEADER(ContentsView, views::View)

 public:
  explicit ContentsView(BrowserWindowInterface* browser)
      // Always of the normal profile, also from an incognito window.
      : settings_(browser->GetProfile()->GetOriginalProfile()) {
    const size_t last_tab = g_last_tab;
    tabs_ = AddChildView(std::make_unique<ClassicTabs>(
        base::BindRepeating([](size_t tab) { g_last_tab = tab; })));
    tabs_->AddPage(l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_BASICS),
                   CreateBasicsPage(settings_, browser));
    tabs_->AddPage(
        l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_PERSONAL_STUFF),
        CreatePersonalStuffPage(settings_, browser));
    tabs_->AddPage(
        l10n_util::GetStringUTF16(IDS_CLASSIC_OPTIONS_UNDER_THE_HOOD),
        CreateUnderTheHoodPage(settings_, browser));
    tabs_->Select(last_tab);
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
    return gfx::Size(kContentsSize.width() + GetExtraWidth(),
                     kContentsSize.height());
  }
  void Layout(PassKey) override {
    gfx::Rect bounds = kTabsBounds;
    bounds.set_width(width() - (kContentsSize.width() - bounds.width()));
    tabs_->SetBoundsRect(bounds);
  }

 private:
  int GetExtraWidth() const {
    int extra = 0;
    for (const views::View* page : tabs_->pages()) {
      if (const auto* const fixed = views::AsViewClass<FixedPage>(page)) {
        extra = std::max(extra, fixed->GetExtraWidth());
      }
    }
    return extra;
  }

  Settings settings_;
  raw_ptr<ClassicTabs> tabs_;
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
