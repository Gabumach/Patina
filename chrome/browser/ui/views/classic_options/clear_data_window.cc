// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/classic_options/clear_data_window.h"

#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "chrome/browser/browsing_data/classic_clear_data.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/views/classic_options/options_controls.h"
#include "chrome/browser/ui/views/classic_options/options_settings.h"
#include "chrome/grit/generated_resources.h"
#include "components/browsing_data/core/pref_names.h"
#include "components/constrained_window/constrained_window_views.h"
#include "ui/base/base_window.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/mojom/ui_base_types.mojom-shared.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/views/controls/button/checkbox.h"
#include "ui/views/controls/combobox/combobox.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/throbber.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"
#include "ui/views/window/dialog_client_view.h"
#include "ui/views/window/dialog_delegate.h"

namespace classic_options {

namespace {

// All measured in a picture of the real window.
constexpr gfx::Size kContentsSize(368, 224);
constexpr int kMargin = 9;
constexpr int kTitleMiddle = 15;
constexpr int kCheckboxX = 21;
constexpr int kFirstCheckboxMiddle = 38;
constexpr int kCheckboxDistance = 27;
constexpr int kPeriodMiddle = 204;
constexpr int kPeriodSpacing = 6;
constexpr int kPeriodWidth = 148;
constexpr int kPeriodHeight = 24;
constexpr auto kButtonInsets = gfx::Insets::TLBR(28, 10, 10, 4);

struct Item {
  const char* setting;
  int text_id;
};
constexpr auto kItems = std::to_array<Item>({
    {browsing_data::prefs::kDeleteBrowsingHistory,
     IDS_CLASSIC_CLEAR_DATA_HISTORY},
    {browsing_data::prefs::kDeleteDownloadHistory,
     IDS_CLASSIC_CLEAR_DATA_DOWNLOADS},
    {browsing_data::prefs::kDeleteCache, IDS_CLASSIC_CLEAR_DATA_CACHE},
    {browsing_data::prefs::kDeleteCookies, IDS_CLASSIC_CLEAR_DATA_COOKIES},
    {browsing_data::prefs::kDeletePasswords, IDS_CLASSIC_CLEAR_DATA_PASSWORDS},
    {browsing_data::prefs::kDeleteFormData, IDS_CLASSIC_CLEAR_DATA_FORMS},
});
// In the order of browsing_data::TimePeriod.
constexpr auto kPeriods = std::to_array<int>({
    IDS_CLASSIC_CLEAR_DATA_HOUR,
    IDS_CLASSIC_CLEAR_DATA_DAY,
    IDS_CLASSIC_CLEAR_DATA_WEEK,
    IDS_CLASSIC_CLEAR_DATA_4WEEKS,
    IDS_CLASSIC_CLEAR_DATA_EVERYTHING,
});

class ClearDataView : public views::View {
  METADATA_HEADER(ClearDataView, views::View)

 public:
  ClearDataView(Profile* profile, base::RepeatingClosure changed)
      : settings_(profile) {
    title_ = AddChildView(
        CreateText(l10n_util::GetStringUTF16(IDS_CLASSIC_CLEAR_DATA_LABEL)));
    for (const Item& item : kItems) {
      checkboxes_.push_back(AddChildView(CreateCheckbox(
          settings_, {.setting = item.setting, .text_id = item.text_id})));
    }
    std::u16string period_text =
        l10n_util::GetStringUTF16(IDS_CLASSIC_CLEAR_DATA_PERIOD);
    period_label_ = AddChildView(CreateText(period_text));
    std::vector<Choice> choices;
    for (int i = 0; i < static_cast<int>(kPeriods.size()); ++i) {
      choices.push_back(
          {base::Value(i), l10n_util::GetStringUTF16(kPeriods[i])});
    }
    period_ = AddChildView(
        CreateCombobox(settings_, browsing_data::prefs::kDeleteTimePeriod,
                       std::move(period_text), std::move(choices)));
    if (!period_->GetSelectedIndex()) {
      period_->SetSelectedIndex(0);  // Today has one that Chrome 5 hadn't.
    }
    for (views::Checkbox* const checkbox : checkboxes_) {
      subscriptions_.push_back(checkbox->AddCheckedChangedCallback(changed));
    }
  }
  ~ClearDataView() override {
    // They use the settings.
    title_ = nullptr;
    period_label_ = nullptr;
    period_ = nullptr;
    checkboxes_.clear();
    subscriptions_.clear();
    RemoveAllChildViews();
  }

  std::vector<std::string> GetItems() const {
    std::vector<std::string> items;
    for (size_t i = 0; i < checkboxes_.size(); ++i) {
      if (checkboxes_[i]->GetChecked()) {
        items.push_back(kItems[i].setting);
      }
    }
    return items;
  }
  int GetPeriod() const {
    return static_cast<int>(period_->GetSelectedIndex().value_or(0));
  }
  void Lock() {
    for (views::Checkbox* const checkbox : checkboxes_) {
      checkbox->SetEnabled(false);
    }
    period_->SetEnabled(false);
  }

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    int width = kContentsSize.width();
    for (const views::Checkbox* const checkbox : checkboxes_) {
      width = std::max(
          width, kCheckboxX + checkbox->GetPreferredSize({}).width() + kMargin);
    }
    width =
        std::max(width, kMargin + period_label_->GetPreferredSize({}).width() +
                            kPeriodSpacing + PeriodWidth() + kMargin);
    return gfx::Size(width, kContentsSize.height());
  }
  void Layout(PassKey) override {
    Place(title_, kMargin, kTitleMiddle);
    for (size_t i = 0; i < checkboxes_.size(); ++i) {
      Place(checkboxes_[i], kCheckboxX,
            kFirstCheckboxMiddle + kCheckboxDistance * static_cast<int>(i));
    }
    Place(period_label_, kMargin, kPeriodMiddle);
    period_->SetBounds(period_label_->bounds().right() + kPeriodSpacing,
                       kPeriodMiddle - kPeriodHeight / 2, PeriodWidth(),
                       kPeriodHeight);
  }

 private:
  int PeriodWidth() const {
    return std::max(kPeriodWidth, period_->GetPreferredSize({}).width());
  }
  static void Place(views::View* view, int x, int middle) {
    const gfx::Size size = view->GetPreferredSize({});
    view->SetBounds(x, middle - size.height() / 2, size.width(), size.height());
  }

  Settings settings_;
  raw_ptr<views::Label> title_;
  std::vector<raw_ptr<views::Checkbox>> checkboxes_;
  raw_ptr<views::Label> period_label_;
  raw_ptr<views::Combobox> period_;
  std::vector<base::CallbackListSubscription> subscriptions_;
};

BEGIN_METADATA(ClearDataView)
END_METADATA

// "Clearing..." with a circle that turns, left of the buttons.
class ProgressView : public views::View {
  METADATA_HEADER(ProgressView, views::View)

 public:
  ProgressView() {
    throbber_ = AddChildView(std::make_unique<views::Throbber>());
    text_ = AddChildView(
        CreateText(l10n_util::GetStringUTF16(IDS_CLASSIC_CLEAR_DATA_DELETING)));
    throbber_->SetVisible(false);
    text_->SetVisible(false);
  }

  void Start() {
    throbber_->SetVisible(true);
    throbber_->Start();
    text_->SetVisible(true);
  }

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(16 + 8 + text_->GetPreferredSize({}).width(), 16);
  }
  void Layout(PassKey) override {
    throbber_->SetBounds(0, 0, 16, 16);
    text_->SetBounds(24, 0, width() - 24, height());
  }

 private:
  raw_ptr<views::Throbber> throbber_;
  raw_ptr<views::Label> text_;
};

BEGIN_METADATA(ProgressView)
END_METADATA

}  // namespace

}  // namespace classic_options

// Not in a namespace, for WidgetDelegate's list of friends.
class ClassicClearDataWindow : public views::DialogDelegate {
 public:
  // Always of the normal profile, also from an incognito window.
  explicit ClassicClearDataWindow(Profile* profile) : profile_(profile) {
    SetOwnedByWidget(OwnedByWidgetPassKey());
    SetModalType(ui::mojom::ModalType::kWindow);
    SetTitle(IDS_CLASSIC_CLEAR_DATA_TITLE);
    SetShowIcon(true);
    set_margins(gfx::Insets());
    SetButtons(static_cast<int>(ui::mojom::DialogButton::kOk) |
               static_cast<int>(ui::mojom::DialogButton::kCancel));
    // Chrome 5: Enter doesn't delete anything.
    SetDefaultButton(static_cast<int>(ui::mojom::DialogButton::kCancel));
    SetButtonLabel(ui::mojom::DialogButton::kOk,
                   l10n_util::GetStringUTF16(IDS_CLASSIC_CLEAR_DATA_COMMIT));
    SetButtonLabel(ui::mojom::DialogButton::kCancel,
                   l10n_util::GetStringUTF16(IDS_CLASSIC_PAGE_INFO_CLOSE));
    SetAcceptCallbackWithClose(base::BindRepeating(
        &ClassicClearDataWindow::Start, base::Unretained(this)));
    progress_ = SetExtraView(std::make_unique<classic_options::ProgressView>());
    view_ = SetContentsView(std::make_unique<classic_options::ClearDataView>(
        profile, base::BindRepeating(&ClassicClearDataWindow::UpdateButtons,
                                     base::Unretained(this))));
    UpdateButtons();
  }

  // views::DialogDelegate:
  void OnWidgetInitialized() override {
    views::DialogDelegate::OnWidgetInitialized();
    if (GetDialogClientView()) {
      GetDialogClientView()->SetButtonRowInsets(classic_options::kButtonInsets);
    }
  }
  void WindowClosing() override {
    view_ = nullptr;
    progress_ = nullptr;
    views::DialogDelegate::WindowClosing();
  }
  bool OnCloseRequested(views::Widget::ClosedReason reason) override {
    return !is_running_;
  }

 private:
  void UpdateButtons() {
    if (!view_) {
      return;  // Still being made.
    }
    SetButtonEnabled(ui::mojom::DialogButton::kOk,
                     !is_running_ && !view_->GetItems().empty());
    SetButtonEnabled(ui::mojom::DialogButton::kCancel, !is_running_);
  }

  // Returns false: the window stays until everything is gone.
  bool Start() {
    if (is_running_) {
      return false;
    }
    is_running_ = true;
    view_->Lock();
    progress_->Start();
    UpdateButtons();
    classic::ClearData(profile_, view_->GetItems(), view_->GetPeriod(),
                       base::BindOnce(&ClassicClearDataWindow::OnDone,
                                      weak_factory_.GetWeakPtr()));
    return false;
  }

  void OnDone() {
    is_running_ = false;
    if (GetWidget()) {
      GetWidget()->Close();
    }
  }

  const raw_ptr<Profile> profile_;
  raw_ptr<classic_options::ClearDataView> view_ = nullptr;
  raw_ptr<classic_options::ProgressView> progress_ = nullptr;
  bool is_running_ = false;
  base::WeakPtrFactory<ClassicClearDataWindow> weak_factory_{this};
};

namespace classic_options {

bool ShowClearDataWindow(BrowserWindowInterface* browser) {
  if (!classic::Numbers().options_is_window || !browser->GetWindow()) {
    return false;
  }
  ShowClearDataWindowOver(browser, browser->GetWindow()->GetNativeWindow());
  return true;
}

void ShowClearDataWindowOver(BrowserWindowInterface* browser,
                             gfx::NativeWindow parent) {
  constrained_window::CreateBrowserModalDialogViews(
      std::make_unique<ClassicClearDataWindow>(
          browser->GetProfile()->GetOriginalProfile()),
      parent)
      ->Show();
}

}  // namespace classic_options
