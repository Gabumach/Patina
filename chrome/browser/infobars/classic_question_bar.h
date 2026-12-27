// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_INFOBARS_CLASSIC_QUESTION_BAR_H_
#define CHROME_BROWSER_INFOBARS_CLASSIC_QUESTION_BAR_H_

#include <memory>
#include <string>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "url/gurl.h"

namespace content {
class WebContents;
}

namespace infobars {
class InfoBar;
}

// A bar above the page with a question and two buttons, like Chrome 5 and 25
// had for what 156 asks in bubbles: may a page know where you are, should the
// password be saved.
//
// It's there as long as this object. Navigating doesn't close it, whoever has
// the object decides that.
class ClassicQuestionBar {
 public:
  struct Question {
    Question();
    Question(Question&&);
    ~Question();

    int icon_id = 0;
    std::u16string text;
    std::u16string yes_text;
    std::u16string no_text;
    // "Learn more", or nothing.
    GURL link;
    // Chrome 5: green, for "may this page know where you are". If not: yellow.
    bool is_about_location = false;

    // One of them is called, once. The bar is already on its way out then, and
    // the object may be deleted.
    base::OnceClosure yes;
    base::OnceClosure no;
    base::OnceClosure closed;  // The x.
  };

  // Null if this page can't have bars.
  static std::unique_ptr<ClassicQuestionBar> Show(
      content::WebContents* web_contents,
      Question question);

  ClassicQuestionBar(const ClassicQuestionBar&) = delete;
  ClassicQuestionBar& operator=(const ClassicQuestionBar&) = delete;
  ~ClassicQuestionBar();

 private:
  class Delegate;

  ClassicQuestionBar();

  // Null when it was answered or its tab is gone.
  raw_ptr<infobars::InfoBar> infobar_ = nullptr;
  base::WeakPtrFactory<ClassicQuestionBar> weak_factory_{this};
};

#endif  // CHROME_BROWSER_INFOBARS_CLASSIC_QUESTION_BAR_H_
