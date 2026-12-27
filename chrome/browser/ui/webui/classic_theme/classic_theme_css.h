// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_CLASSIC_THEME_CLASSIC_THEME_CSS_H_
#define CHROME_BROWSER_UI_WEBUI_CLASSIC_THEME_CLASSIC_THEME_CSS_H_

#include <string>
#include <string_view>

class Profile;

namespace classic {

// chrome://theme/<this>
inline constexpr std::string_view kThemeCssPath = "css/classic_theme.css";

// The browser's theme as CSS variables, for the new tab pages of all eras:
//
//   --theme-ntp-text: rgb(0 0 0);         every color in the theme's manifest
//   --theme-ntp-background-image          url(...)
//   --theme-ntp-background-position, --theme-ntp-background-repeat
//   --theme-ntp-attribution-display       block, if the theme has a picture for
//                                         "Theme created by"
//   --theme-ntp-attribution-left, -right, -align
//
// Only what the theme has, so a page brings its own default:
//   color: var(--theme-ntp-text, black);
//
// Chrome 5 and 25 put the values into the page's CSS: ntp_resource_cache.cc.
std::string GetThemeCss(Profile* profile);

}  // namespace classic

#endif  // CHROME_BROWSER_UI_WEBUI_CLASSIC_THEME_CLASSIC_THEME_CSS_H_
