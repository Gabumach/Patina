// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_CLASSIC_SAD_TAB_H_
#define CHROME_BROWSER_UI_VIEWS_CLASSIC_SAD_TAB_H_

#include <string>
#include <vector>

#include "base/functional/callback_forward.h"
#include "base/memory/raw_ptr.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"

namespace views {
class Label;
class Link;
class MdTextButton;
}  // namespace views

// "Aw, Snap!" as it was: white text on dark blue (SadTabView in Chrome 5 and
// Chrome 25), or gray and from the left (47 and 66). SadTabView fills itself
// with this.
class ClassicSadTab : public views::View {
  METADATA_HEADER(ClassicSadTab, views::View)

 public:
  struct Contents {
    // The process was ended or ran out of memory. Chrome 25 had another page
    // for that.
    bool was_killed = false;
    // 156's advice for a page that crashes again and again. Empty the first
    // time, which shows the old text.
    std::u16string repeated_message;
    std::vector<std::u16string> repeated_advice;
    std::u16string error_code;
    std::u16string button_title;
  };

  ClassicSadTab(const Contents& contents,
                base::RepeatingClosure button_callback,
                base::RepeatingClosure help_callback);
  ClassicSadTab(const ClassicSadTab&) = delete;
  ClassicSadTab& operator=(const ClassicSadTab&) = delete;
  ~ClassicSadTab() override;

  views::Label* title() { return title_; }
  views::Label* message() { return message_; }
  // Null in Chrome 5, which only said to press Reload.
  views::MdTextButton* button() { return button_; }

  // views::View:
  void Layout(PassKey) override;

 private:
  // Chrome 47 and 66.
  void InitGray(const Contents& contents,
                base::RepeatingClosure button_callback,
                base::RepeatingClosure help_callback);
  void LayoutGray();

  raw_ptr<views::Label> title_ = nullptr;
  raw_ptr<views::Label> message_ = nullptr;
  raw_ptr<views::MdTextButton> button_ = nullptr;
  // Only for Chrome 47 and 66.
  raw_ptr<views::Link> link_ = nullptr;
  raw_ptr<views::Label> error_code_ = nullptr;
  // From top to bottom, without the error code.
  std::vector<raw_ptr<views::View>> rows_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_CLASSIC_SAD_TAB_H_
