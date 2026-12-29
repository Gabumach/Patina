// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_SITE_DATA_CLASSIC_COOKIE_WINDOW_H_
#define CHROME_BROWSER_UI_VIEWS_SITE_DATA_CLASSIC_COOKIE_WINDOW_H_

namespace content {
class WebContents;
}

namespace views {
class Widget;
}

// Chrome 25 to 66: "Cookies set by this page" (CollectedCookiesViews), with the
// allowed and the blocked ones on two tabs. Opened by
// PageSpecificSiteDataDialogController. Null if the era has none
// (`cookie_window_style`).
views::Widget* MaybeShowClassicCookieWindow(content::WebContents* web_contents);

#endif  // CHROME_BROWSER_UI_VIEWS_SITE_DATA_CLASSIC_COOKIE_WINDOW_H_
