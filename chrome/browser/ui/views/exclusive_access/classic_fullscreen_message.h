// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_EXCLUSIVE_ACCESS_CLASSIC_FULLSCREEN_MESSAGE_H_
#define CHROME_BROWSER_UI_VIEWS_EXCLUSIVE_ACCESS_CLASSIC_FULLSCREEN_MESSAGE_H_

#include <string>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "components/fullscreen_control/subtle_notification_view.h"
#include "ui/base/metadata/metadata_header_macros.h"

namespace views {
class Label;
class Link;
}  // namespace views

// "Exit full screen (F11)" at the top of the screen, a link in a black box
// (Chrome 5) or in a white one below the edge (Chrome 25).
class ClassicFullscreenMessage : public SubtleNotificationView {
  METADATA_HEADER(ClassicFullscreenMessage, SubtleNotificationView)

 public:
  explicit ClassicFullscreenMessage(base::RepeatingClosure exit);
  ClassicFullscreenMessage(const ClassicFullscreenMessage&) = delete;
  ClassicFullscreenMessage& operator=(const ClassicFullscreenMessage&) = delete;
  ~ClassicFullscreenMessage() override;

  // `all` is 156's text, for screen readers. `link` can be empty.
  void SetTexts(const std::u16string& all,
                const std::u16string& message,
                const std::u16string& link);

  // Of the window, the room for the shadow included.
  static int GetDistanceFromTop();
  static float GetOpacity();
  // If not, it slides in from the top.
  static bool Fades();

  // views::View:
  void OnPaint(gfx::Canvas* canvas) override;

 private:
  // Chrome 66: the base class draws everything.
  const bool is_newer_;
  const bool is_black_;
  raw_ptr<views::Label> message_ = nullptr;
  raw_ptr<views::Link> link_ = nullptr;
};

#endif  // CHROME_BROWSER_UI_VIEWS_EXCLUSIVE_ACCESS_CLASSIC_FULLSCREEN_MESSAGE_H_
