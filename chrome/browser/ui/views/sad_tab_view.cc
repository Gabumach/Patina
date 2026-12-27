// Copyright 2012 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/sad_tab_view.h"

#include <algorithm>
#include <iterator>
#include <memory>
#include <string>

#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/ui/sad_tab_controller.h"
#include "chrome/browser/ui/views/classic_sad_tab.h"
#include "components/strings/grit/components_strings.h"
#include "content/public/common/result_codes.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/compositor/layer.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/webview/webview.h"
#include "ui/views/widget/widget.h"

SadTabView::SadTabView(SadTabController* controller,
                       SadTabKind kind,
                       int title_id,
                       int message_id,
                       std::vector<int> sub_message_ids,
                       int error_code_format_id,
                       int error_code,
                       int button_title_id,
                       int help_link_title_id)
    : controller_(controller), kind_(kind) {
  // Chrome 5: white text on dark blue. 156 originally: an icon, the texts and a
  // button from the left on the dialog's background.
  ClassicSadTab::Contents contents;
  contents.was_killed = kind != SAD_TAB_KIND_CRASHED;
  if (message_id != IDS_SAD_TAB_MESSAGE) {
    contents.repeated_message = l10n_util::GetStringUTF16(message_id);
  }
  std::ranges::transform(sub_message_ids,
                         std::back_inserter(contents.repeated_advice),
                         l10n_util::GetStringUTF16);
  contents.error_code = l10n_util::GetStringFUTF16(
      error_code_format_id,
      base::UTF8ToUTF16(content::CrashExitCodeToString(error_code)));
  contents.button_title = l10n_util::GetStringUTF16(button_title_id);

  SetUseDefaultFillLayout(true);
  auto* classic_sad_tab = AddChildView(std::make_unique<ClassicSadTab>(
      contents,
      base::BindRepeating(&SadTabController::PerformAction,
                          base::Unretained(controller_),
                          SadTab::Action::kButton),
      base::BindRepeating(&SadTabController::PerformAction,
                          base::Unretained(controller_),
                          SadTab::Action::kHelpLink)));
  title_ = classic_sad_tab->title();
  message_ = classic_sad_tab->message();
  action_button_ = classic_sad_tab->button();

  // Needed to ensure this View is drawn even if a sibling (such as dev tools)
  // has a z-order.
  SetPaintToLayer();

  // Make the accessibility role of this view an alert dialog, and
  // put focus on the action button. This causes screen readers to
  // immediately announce the text of this view.
  GetViewAccessibility().SetRole(ax::mojom::Role::kDialog);
}

SadTabView::~SadTabView() = default;

void SadTabView::AddedToWidget() {
  if (action_button_ && action_button_->GetWidget() &&
      action_button_->GetWidget()->IsActive()) {
    action_button_->RequestFocus();
  }
}

gfx::RoundedCornersF SadTabView::GetBackgroundRadii() const {
  CHECK(layer());
  return layer()->rounded_corner_radii();
}

void SadTabView::SetBackgroundRadii(const gfx::RoundedCornersF& radii) {
  // Since SadTabView paints onto its own layer and it is leaf layer, we can
  // round the background by applying rounded corners to the layer without
  // clipping any other browser content.
  CHECK(layer());
  layer()->SetRoundedCornerRadius(radii);
  layer()->SetIsFastRoundedCorner(/*enable=*/true);
}

void SadTabView::OnPaint(gfx::Canvas* canvas) {
  if (!painted_) {
    controller_->RecordFirstPaint();
    painted_ = true;
  }
  View::OnPaint(canvas);
}

BEGIN_METADATA(SadTabView)
END_METADATA
