// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_PAGES_H_
#define CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_PAGES_H_

#include <memory>

#include "ui/views/view.h"

class BrowserWindowInterface;

namespace classic_options {

class Settings;

// The three tabs of Chrome 5's options window. general_page_view.cc,
// content_page_view.cc and advanced_contents_view.cc in its source.
// They have to go before `settings` does.
std::unique_ptr<views::View> CreateBasicsPage(Settings& settings,
                                              BrowserWindowInterface* browser);
std::unique_ptr<views::View> CreatePersonalStuffPage(
    Settings& settings,
    BrowserWindowInterface* browser);
std::unique_ptr<views::View> CreateUnderTheHoodPage(
    Settings& settings,
    BrowserWindowInterface* browser);

}  // namespace classic_options

#endif  // CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_PAGES_H_
