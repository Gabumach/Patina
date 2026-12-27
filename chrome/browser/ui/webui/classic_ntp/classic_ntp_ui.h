// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_CLASSIC_NTP_CLASSIC_NTP_UI_H_
#define CHROME_BROWSER_UI_WEBUI_CLASSIC_NTP_CLASSIC_NTP_UI_H_

#include "chrome/common/webui_url_constants.h"
#include "content/public/browser/web_ui_controller.h"
#include "content/public/browser/webui_config.h"
#include "content/public/common/url_constants.h"

class ClassicNtpUI;
class PrefRegistrySimple;

// Tells the browser "chrome://classic-ntp exists, and ClassicNtpUI runs it".
// Registered in chrome_web_ui_configs.cc.
class ClassicNtpUIConfig : public content::DefaultWebUIConfig<ClassicNtpUI> {
 public:
  ClassicNtpUIConfig()
      : DefaultWebUIConfig(content::kChromeUIScheme,
                           chrome::kChromeUIClassicNtpHost) {}
};

// Chrome 5's new tab page. One of these is made for every tab showing it.
class ClassicNtpUI : public content::WebUIController {
 public:
  explicit ClassicNtpUI(content::WebUI* web_ui);

  ClassicNtpUI(const ClassicNtpUI&) = delete;
  ClassicNtpUI& operator=(const ClassicNtpUI&) = delete;

  // Chrome 5: MostVisitedHandler::RegisterUserPrefs. Every setting has to be
  // announced at startup before it can be used. Called in browser_prefs.cc.
  static void RegisterProfilePrefs(PrefRegistrySimple* registry);
};

#endif  // CHROME_BROWSER_UI_WEBUI_CLASSIC_NTP_CLASSIC_NTP_UI_H_
