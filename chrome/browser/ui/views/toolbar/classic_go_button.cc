// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/toolbar/classic_go_button.h"

#include "base/functional/bind.h"
#include "base/i18n/rtl.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/search_engines/template_url_service_factory.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/omnibox/omnibox_controller.h"
#include "chrome/browser/ui/omnibox/omnibox_edit_model.h"
#include "chrome/browser/ui/views/location_bar/location_bar_view.h"
#include "chrome/browser/ui/views/omnibox/omnibox_view_views.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "components/search_engines/template_url.h"
#include "components/search_engines/template_url_service.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/window_open_disposition_utils.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/metrics.h"

ClassicGoButton::ClassicGoButton(LocationBarView* location_bar,
                                 BrowserWindowInterface* browser)
    : ToolbarButton(base::BindRepeating(&ClassicGoButton::ButtonPressed,
                                        base::Unretained(this))),
      location_bar_(location_bar),
      browser_(browser) {
  // Middle click opens in a new tab.
  SetTriggerableEventFlags(ui::EF_LEFT_MOUSE_BUTTON |
                           ui::EF_MIDDLE_MOUSE_BUTTON);
  GetViewAccessibility().SetName(l10n_util::GetStringUTF16(IDS_ACCNAME_GO));
  SetVisibleMode(Mode::kGo);
}

ClassicGoButton::~ClassicGoButton() = default;

void ClassicGoButton::ChangeMode(Mode mode, bool force) {
  intended_mode_ = mode;

  // Chrome 5's rule, word for word: change now if forced, if the mouse is not
  // on the button, or if the change can't cause a wrong click. Otherwise it
  // happens later, in OnMouseExited() or OnButtonTimer().
  if (force || GetState() != STATE_HOVERED ||
      (mode == Mode::kStop ? !stop_timer_.IsRunning()
                           : visible_mode_ != Mode::kStop)) {
    stop_timer_.Stop();
    SetVisibleMode(mode);
  }
}

void ClassicGoButton::OnMouseExited(const ui::MouseEvent& event) {
  ToolbarButton::OnMouseExited(event);
  ChangeMode(intended_mode_, /*force=*/true);
}

std::u16string ClassicGoButton::GetRenderedTooltipText(
    const gfx::Point& p) const {
  // Chrome 5: GoButton::GetTooltipText()
  if (visible_mode_ == Mode::kStop) {
    return l10n_util::GetStringUTF16(IDS_TOOLTIP_STOP);
  }

  std::u16string text = location_bar_->omnibox_view()->GetText();
  if (text.empty()) {
    return std::u16string();
  }
  if (base::i18n::IsRTL()) {
    base::i18n::WrapStringWithLTRFormatting(&text);
  }

  const OmniboxEditModel* const model =
      location_bar_->GetOmniboxController()->edit_model();
  if (model->CurrentTextIsURL()) {
    return l10n_util::GetStringFUTF16(IDS_TOOLTIP_GO_SITE, text);
  }

  const TemplateURLService* const engines =
      TemplateURLServiceFactory::GetForProfile(location_bar_->GetProfile());
  if (!engines) {
    return std::u16string();
  }
  const TemplateURL* const engine =
      model->is_keyword_selected()
          ? engines->GetTemplateURLForKeyword(model->keyword())
          : engines->GetDefaultSearchProvider();
  if (!engine) {
    return std::u16string();
  }
  return l10n_util::GetStringFUTF16(
      IDS_TOOLTIP_GO_SEARCH, engine->AdjustedShortNameForLocaleDirection(),
      text);
}

void ClassicGoButton::ButtonPressed(const ui::Event& event) {
  if (visible_mode_ == Mode::kStop) {
    chrome::ExecuteCommand(browser_, IDC_STOP);  // Chrome 5: browser_->Stop()
    // You clicked, so the picture may change even with the mouse still on it.
    ChangeMode(Mode::kGo, /*force=*/true);
    return;
  }

  if (stop_timer_.IsRunning()) {
    return;  // The second half of a double click.
  }

  // Start the timer first: loading can begin before the next line returns.
  stop_timer_.Start(FROM_HERE, views::GetDoubleClickInterval(), this,
                    &ClassicGoButton::OnButtonTimer);

  // Chrome 5: browser_->Go(disposition), which was LocationBar::AcceptInput().
  // Does the same as pressing Enter in the bar.
  location_bar_->GetOmniboxController()->edit_model()->OpenCurrentSelection(
      event.time_stamp(), ui::DispositionFromEventFlags(event.flags()));
}

void ClassicGoButton::SetVisibleMode(Mode mode) {
  visible_mode_ = mode;
  if (mode == Mode::kStop) {
    SetClassicImages(IDR_STOP, IDR_STOP_H, IDR_STOP_P, 0, IDR_CLASSIC_GO_MASK);
  } else {
    SetClassicImages(IDR_GO, IDR_GO_H, IDR_GO_P, 0, IDR_CLASSIC_GO_MASK);
  }
}

void ClassicGoButton::OnButtonTimer() {
  ChangeMode(intended_mode_, /*force=*/true);
}

BEGIN_METADATA(ClassicGoButton)
END_METADATA
