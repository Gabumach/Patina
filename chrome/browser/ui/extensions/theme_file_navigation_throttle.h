// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_EXTENSIONS_THEME_FILE_NAVIGATION_THROTTLE_H_
#define CHROME_BROWSER_UI_EXTENSIONS_THEME_FILE_NAVIGATION_THROTTLE_H_

#include "content/public/browser/navigation_throttle.h"

class GURL;

// Installs a theme when the user opens its .crx file from the disk: dropped on
// a page or on the tabs, typed in the address bar, given on the command line or
// clicked on the download shelf. 156 originally: downloads the file to the
// download folder and says that it is harmful.
//
// Extensions show the install window with their permissions first.
class ThemeFileNavigationThrottle : public content::NavigationThrottle {
 public:
  static void MaybeCreateAndAdd(content::NavigationThrottleRegistry& registry);

  // Whether `url` is a .crx file on the disk.
  static bool IsCrxFile(const GURL& url);

  explicit ThemeFileNavigationThrottle(
      content::NavigationThrottleRegistry& registry);
  ThemeFileNavigationThrottle(const ThemeFileNavigationThrottle&) = delete;
  ThemeFileNavigationThrottle& operator=(const ThemeFileNavigationThrottle&) =
      delete;
  ~ThemeFileNavigationThrottle() override;

  // content::NavigationThrottle:
  ThrottleCheckResult WillStartRequest() override;
  const char* GetNameForLogging() override;
};

#endif  // CHROME_BROWSER_UI_EXTENSIONS_THEME_FILE_NAVIGATION_THROTTLE_H_
