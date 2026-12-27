// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/extensions/classic_installed_bubble.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/i18n/rtl.h"
#include "base/memory/raw_ptr.h"
#include "chrome/browser/ui/extensions/extension_post_install_dialog_model.h"
#include "chrome/browser/ui/views/extensions/extension_view_utils.h"
#include "chrome/browser/ui/views/extensions/extensions_container_views.h"
#include "chrome/grit/branded_strings.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "extensions/browser/ui_util.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/strings/grit/ui_strings.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/link.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"

namespace extensions {

namespace {

constexpr int kIconSize = 43;
constexpr int kTextWidth = 285;
// kPanelHorizMargin and kPanelVertMargin.
constexpr int kPanelMargin = 13;
constexpr int kOuterMargin = kPanelMargin - 10;
constexpr int kGapBetweenTexts = kPanelMargin - 8;
// The heading starts a little above the icon.
constexpr int kTextShift = -4;

class InstalledView : public views::View {
  METADATA_HEADER(InstalledView, views::View)

 public:
  InstalledView(const ExtensionPostInstallDialogModel& model,
                bool has_button,
                base::OnceClosure show_shortcuts)
      : show_shortcuts_(std::move(show_shortcuts)) {
    icon_ = AddChildView(std::make_unique<views::ImageView>());
    icon_->SetImage(ui::ImageModel::FromImageSkia(
        model.MakeIconOfSize(gfx::Size(kIconSize, kIconSize))));

    std::u16string name =
        ui_util::GetFixupExtensionNameForUIDisplay(model.extension_name());
    base::i18n::AdjustStringForLocaleDirection(&name);
    const bool old_texts = classic::Numbers().installed_bubble_is_short;
    // "X is now installed." or "X has been added to Chrome".
    heading_ = AddText(
        l10n_util::GetStringFUTF16(old_texts ? IDS_CLASSIC_INSTALLED_HEADING
                                             : IDS_EXTENSION_INSTALLED_HEADING,
                                   name));
    heading_->SetFontList(heading_->font_list().DeriveWithSizeDelta(3));

    if (model.show_how_to_use()) {
      // Chrome 5 didn't explain a button, there were no shortcuts to tell.
      if (!old_texts || !has_button || model.show_key_binding()) {
        AddText(model.GetHowToUseText());
      }
    } else if (has_button && !old_texts) {
      // 156 originally: nothing for extensions with manifest version 3.
      AddText(l10n_util::GetStringUTF16(
          IDS_EXTENSION_INSTALLED_BROWSER_ACTION_INFO));
    }
    if (model.show_how_to_manage()) {
      AddText(l10n_util::GetStringUTF16(
          old_texts ? IDS_CLASSIC_INSTALLED_MANAGE
                    : IDS_EXTENSION_INSTALLED_MANAGE_INFO));
    }
    if (model.show_key_binding()) {
      link_ =
          AddChildView(std::make_unique<views::Link>(l10n_util::GetStringUTF16(
              IDS_EXTENSION_INSTALLED_MANAGE_SHORTCUTS_LINK_TEXT)));
      link_->SetCallback(base::BindRepeating(&InstalledView::OnLinkClicked,
                                             base::Unretained(this)));
    }

    close_ =
        AddChildView(std::make_unique<views::ImageButton>(base::BindRepeating(
            &InstalledView::CloseBubble, base::Unretained(this))));
    const auto picture = [](int id) {
      return ui::ImageModel::FromImageSkia(
          *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id));
    };
    close_->SetImageModel(views::Button::STATE_NORMAL, picture(IDR_CLOSE_BAR));
    close_->SetImageModel(views::Button::STATE_HOVERED,
                          picture(IDR_CLOSE_BAR_H));
    close_->SetImageModel(views::Button::STATE_PRESSED,
                          picture(IDR_CLOSE_BAR_P));
    close_->SetTooltipText(l10n_util::GetStringUTF16(IDS_APP_ACCNAME_CLOSE));
  }
  ~InstalledView() override = default;

  std::u16string GetHeading() const {
    return std::u16string(heading_->GetText());
  }

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(
        2 * kOuterMargin + kIconSize + 3 * kPanelMargin + kTextWidth,
        std::max(PlaceTexts(/*move=*/false) + kOuterMargin,
                 kIconSize + 2 * kOuterMargin));
  }

  void Layout(PassKey) override {
    const gfx::Size icon = icon_->GetPreferredSize({});
    icon_->SetBounds(kOuterMargin + (kIconSize - icon.width()) / 2,
                     kOuterMargin + (kIconSize - icon.height()) / 2,
                     icon.width(), icon.height());
    PlaceTexts(/*move=*/true);
    const gfx::Size button = close_->GetPreferredSize({});
    // Moved by one, so that it looks right beside the heading.
    close_->SetBounds(width() - button.width() - 1, kOuterMargin - 1,
                      button.width(), button.height());
  }

 private:
  views::Label* AddText(const std::u16string& text) {
    auto* label = AddChildView(std::make_unique<views::Label>(text));
    label->SetMultiLine(true);
    label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    texts_.push_back(label);
    return label;
  }

  // One below the other. Returns the bottom of the last.
  int PlaceTexts(bool move) const {
    constexpr int kLeft = kOuterMargin + kIconSize + kPanelMargin;
    int y = kOuterMargin + kTextShift;
    for (views::Label* text : texts_) {
      const int height = text->GetHeightForWidth(kTextWidth);
      if (move) {
        text->SetBounds(kLeft, y, kTextWidth, height);
      }
      y += height + kGapBetweenTexts;
    }
    if (link_) {
      const gfx::Size size = link_->GetPreferredSize({});
      if (move) {
        link_->SetBounds(width() - 2 * kOuterMargin - size.width(), y,
                         size.width(), size.height());
      }
      y += size.height() + kGapBetweenTexts;
    }
    return y - kGapBetweenTexts;
  }

  void OnLinkClicked() {
    base::OnceClosure show_shortcuts = std::move(show_shortcuts_);
    CloseBubble();
    if (show_shortcuts) {
      std::move(show_shortcuts).Run();
    }
  }

  void CloseBubble() { GetWidget()->Close(); }

  base::OnceClosure show_shortcuts_;
  raw_ptr<views::ImageView> icon_ = nullptr;
  raw_ptr<views::Label> heading_ = nullptr;
  std::vector<raw_ptr<views::Label>> texts_;
  raw_ptr<views::Link> link_ = nullptr;
  raw_ptr<views::ImageButton> close_ = nullptr;
};

BEGIN_METADATA(InstalledView)
END_METADATA

}  // namespace

bool ShowClassicInstalledBubble(gfx::NativeWindow parent,
                                const ExtensionPostInstallDialogModel& model,
                                bool has_button,
                                base::OnceClosure show_shortcuts,
                                base::OnceClosure& on_closed) {
  ExtensionsContainerViews* const container =
      parent ? GetExtensionsContainerViews(parent) : nullptr;
  if (!container || !container->IsVisible()) {
    return false;
  }

  auto view = std::make_unique<InstalledView>(model, has_button,
                                              std::move(show_shortcuts));
  auto bubble = std::make_unique<views::BubbleDialogDelegate>(
      container->GetReferenceButtonForPopup(model.extension_id()),
      views::BubbleBorder::TOP_RIGHT);
  // Only for screen readers.
  bubble->SetTitle(view->GetHeading());
  bubble->SetShowTitle(false);
  bubble->SetShowCloseButton(false);
  bubble->SetButtons(static_cast<int>(ui::mojom::DialogButton::kNone));
  bubble->set_margins(
      gfx::Insets::TLBR(6, 6, classic::Numbers().bubble_bottom_margin, 6));
  bubble->SetContentsView(std::move(view));
  bubble->RegisterWindowClosingCallback(std::move(on_closed));

  views::Widget* widget = views::BubbleDialogDelegate::CreateBubbleDeprecated(
      std::move(bubble), views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET);
  container->ShowWidgetForExtension(widget, model.extension_id());
  return true;
}

}  // namespace extensions
