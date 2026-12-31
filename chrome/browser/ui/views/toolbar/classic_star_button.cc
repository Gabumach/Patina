// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/toolbar/classic_star_button.h"

#include "base/functional/bind.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_element_identifiers.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/view_ids.h"
#include "chrome/browser/ui/views/bookmarks/bookmark_bubble_view.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "components/strings/grit/components_strings.h"
#include "content/public/browser/web_contents.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/classic_ripple.h"
#include "ui/views/controls/focus_ring.h"
#include "ui/views/view_class_properties.h"

ClassicStarButton::ClassicStarButton(BrowserWindowInterface* browser)
    : ToolbarButton(base::BindRepeating(&ClassicStarButton::ButtonPressed,
                                        base::Unretained(this))),
      browser_(browser) {
  SetID(VIEW_ID_STAR_BUTTON);

  // 156's bookmark bubble looks for this name and tells the button it finds
  // when it opens and closes. The star inside 156's address bar had it before.
  SetProperty(views::kElementIdentifierKey, kBookmarkStarViewElementId);
  bubble_subscription_ = AddAnchorCountChangedCallback(base::BindRepeating(
      &ClassicStarButton::OnBubbleCountChanged, base::Unretained(this)));

  // It's in the address bar in the eras with a ripple. (Before the pictures,
  // they would make it a ripple for the toolbar.)
  views::InstallClassicRipple(this, views::ClassicRippleKind::kAddressBarIcon,
                              kColorLocationBarBackground);
  // The dots are at its edge in all eras.
  views::FocusRing::Get(this)->SetClassicInsetCallback(
      base::BindRepeating([] { return 0; }));

  SetStarred(false);
}

ClassicStarButton::~ClassicStarButton() = default;

void ClassicStarButton::SetTab(content::WebContents* contents) {
  if (contents == web_contents()) {
    return;
  }
  Observe(contents);
  starred_observation_.Reset();

  BookmarkTabHelper* const helper =
      contents ? BookmarkTabHelper::FromWebContents(contents) : nullptr;
  if (helper) {
    starred_observation_.Observe(helper);
  }
  SetStarred(helper && helper->is_starred());
}

bool ClassicStarButton::OnMousePressed(const ui::MouseEvent& event) {
  // Chrome 5 ignored a click within 40 ms of the bubble closing.
  ignore_click_ = BookmarkBubbleView::bookmark_bubble() != nullptr;
  return ToolbarButton::OnMousePressed(event);
}

void ClassicStarButton::URLStarredChanged(content::WebContents* web_contents,
                                          bool starred) {
  SetStarred(starred);
}

void ClassicStarButton::WebContentsDestroyed() {
  // The BookmarkTabHelper goes away with its tab.
  starred_observation_.Reset();
}

void ClassicStarButton::ButtonPressed() {
  if (ignore_click_) {
    ignore_click_ = false;
    return;
  }
  // Same as Ctrl+D: bookmarks the page and opens the bubble.
  chrome::ExecuteCommand(browser_, IDC_BOOKMARK_THIS_TAB);
}

void ClassicStarButton::SetStarred(bool starred) {
  starred_ = starred;
  const std::u16string text = l10n_util::GetStringUTF16(
      starred ? IDS_TOOLTIP_STARRED : IDS_TOOLTIP_STAR);
  SetTooltipText(text);
  GetViewAccessibility().SetName(text);
  UpdatePictures();
}

void ClassicStarButton::OnBubbleCountChanged(size_t count) {
  bubble_showing_ = count > 0;
  UpdatePictures();
}

void ClassicStarButton::UpdatePictures() {
  if (bubble_showing_) {
    // Chrome 5: the yellow star stays pushed in while its bubble is open.
    SetClassicImages(IDR_STARRED_P, IDR_STARRED_P, IDR_STARRED_P, 0,
                     IDR_CLASSIC_STAR_MASK);
  } else if (starred_) {
    SetClassicImages(IDR_STARRED, IDR_STARRED_H, IDR_STARRED_P, 0,
                     IDR_CLASSIC_STAR_MASK);
  } else {
    SetClassicImages(IDR_STAR, IDR_STAR_H, IDR_STAR_P, IDR_STAR_D,
                     IDR_CLASSIC_STAR_MASK);
  }
}

BEGIN_METADATA(ClassicStarButton)
END_METADATA
