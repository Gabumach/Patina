// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_PAGE_INFO_CLASSIC_PAGE_INFO_H_
#define CHROME_BROWSER_UI_VIEWS_PAGE_INFO_CLASSIC_PAGE_INFO_H_

#include <memory>

#include "ui/gfx/geometry/insets.h"

class GURL;
class PageInfoBubbleSpecification;

namespace content {
class WebContents;
}  // namespace content

namespace views {
class BubbleDialogDelegateView;
class View;
}  // namespace views

// What the icon next to the address and "View page info" open.
//
// Both have a way to 156's bubble, which has more: "More...". That one also
// opens by itself for dangerous pages, whose warnings are only there.
namespace classic_page_info {

// Chrome 5: a window, "Security Information". Returns false if the era doesn't
// have it or 156's bubble has to be shown.
bool ShowWindow(PageInfoBubbleSpecification& specification);

// Chrome 25: a bubble with two tabs, "Permissions" and "Connection". Returns
// null if 156's bubble has to be shown.
views::BubbleDialogDelegateView* CreateBubble(
    PageInfoBubbleSpecification& specification);

// What's in the small bubble for pages of the browser itself: the logo and "You
// are viewing a secure Chromium page." Null from Chrome 66 on, which only had a
// title.
std::unique_ptr<views::View> CreateInternalPageView();
gfx::Insets GetInternalPageMargins();

}  // namespace classic_page_info

#endif  // CHROME_BROWSER_UI_VIEWS_PAGE_INFO_CLASSIC_PAGE_INFO_H_
