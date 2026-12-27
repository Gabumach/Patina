// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_PERMISSIONS_CLASSIC_PERMISSION_BAR_H_
#define CHROME_BROWSER_UI_VIEWS_PERMISSIONS_CLASSIC_PERMISSION_BAR_H_

#include <memory>

#include "chrome/browser/ui/views/permissions/permission_prompt_desktop.h"

class ClassicQuestionBar;

// A page asks for something: a bar above the page with "Allow" and "Deny", like
// in Chrome 5 and 25. 156 originally: a chip in the address bar with a bubble.
class ClassicPermissionBar : public PermissionPromptDesktop {
 public:
  // Null if it can't be asked in a bar.
  static std::unique_ptr<ClassicPermissionBar> Create(
      content::WebContents* web_contents,
      Delegate* delegate);

  ~ClassicPermissionBar() override;

  // PermissionPromptDesktop:
  permissions::PermissionPromptDisposition GetPromptDisposition()
      const override;

 private:
  ClassicPermissionBar(content::WebContents* web_contents, Delegate* delegate);

  std::unique_ptr<ClassicQuestionBar> bar_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_PERMISSIONS_CLASSIC_PERMISSION_BAR_H_
