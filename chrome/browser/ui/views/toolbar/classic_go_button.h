// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_GO_BUTTON_H_
#define CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_GO_BUTTON_H_

#include <string>

#include "base/memory/raw_ptr.h"
#include "base/timer/timer.h"
#include "chrome/browser/ui/views/toolbar/toolbar_button.h"

class BrowserWindowInterface;
class LocationBarView;

// Chrome 5: GoButton, the arrow at the right end of the address bar. It opens
// what is typed in the bar, and is a stop button while the page is loading.
// (156 has no go button and turns its reload button into stop instead.) Its
// pictures contain the bar's rounded right edge, so it has to touch the bar.
class ClassicGoButton : public ToolbarButton {
  METADATA_HEADER(ClassicGoButton, ToolbarButton)

 public:
  enum class Mode { kGo, kStop };  // Chrome 5: MODE_GO, MODE_STOP

  ClassicGoButton(LocationBarView* location_bar,
                  BrowserWindowInterface* browser);
  ClassicGoButton(const ClassicGoButton&) = delete;
  ClassicGoButton& operator=(const ClassicGoButton&) = delete;
  ~ClassicGoButton() override;

  // Asks for the go or the stop picture. Unless `force` is set, the change
  // waits while the mouse is on the button, so that you don't press stop when
  // you were about to press go.
  void ChangeMode(Mode mode, bool force);

  // ToolbarButton:
  void OnMouseExited(const ui::MouseEvent& event) override;
  std::u16string GetRenderedTooltipText(const gfx::Point& p) const override;

 private:
  void ButtonPressed(const ui::Event& event);
  void SetVisibleMode(Mode mode);
  void OnButtonTimer();

  const raw_ptr<LocationBarView> location_bar_;
  const raw_ptr<BrowserWindowInterface> browser_;

  Mode intended_mode_ = Mode::kGo;  // What ChangeMode() last asked for.
  Mode visible_mode_ = Mode::kGo;   // What the button shows now.

  // Runs for the length of a double click after pressing go. Until it ends
  // the button can't become stop, or a double click would stop the page again.
  base::OneShotTimer stop_timer_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_GO_BUTTON_H_
