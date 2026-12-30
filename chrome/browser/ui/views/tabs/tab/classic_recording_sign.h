// Copyright 2013 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_TABS_TAB_CLASSIC_RECORDING_SIGN_H_
#define CHROME_BROWSER_UI_VIEWS_TABS_TAB_CLASSIC_RECORDING_SIGN_H_

#include <memory>
#include <optional>

#include "base/functional/callback.h"
#include "components/tabs/public/tab_alert.h"
#include "ui/gfx/animation/animation_delegate.h"

namespace gfx {
class Canvas;
class ImageSkia;
class Rect;
class ThrobAnimation;
}  // namespace gfx

// Chrome 25: a red dot that comes and goes on the icon of a tab that uses the
// microphone or the camera. A tab that is being captured has its icon on a
// small projector screen (chrome/browser/ui/views/tabs/tab.cc there).
//
// `tab_recording_sign` in ui/classic/era_numbers.h says which eras have it.
class ClassicRecordingSign : public gfx::AnimationDelegate {
 public:
  // Whether the current era shows `alert` on the tab's icon, and not at the
  // tab's end.
  static bool IsUsedFor(std::optional<tabs::TabAlert> alert);

  // `repaint` is called whenever the sign looks different.
  explicit ClassicRecordingSign(base::RepeatingClosure repaint);
  ClassicRecordingSign(const ClassicRecordingSign&) = delete;
  ClassicRecordingSign& operator=(const ClassicRecordingSign&) = delete;
  ~ClassicRecordingSign() override;

  void SetAlert(std::optional<tabs::TabAlert> alert);

  // Draws `icon` with the sign. Returns false, and draws nothing, if there's
  // none.
  bool Paint(gfx::Canvas* canvas,
             const gfx::ImageSkia& icon,
             const gfx::Rect& icon_bounds);

 private:
  // gfx::AnimationDelegate:
  void AnimationProgressed(const gfx::Animation* animation) override;

  base::RepeatingClosure repaint_;
  std::optional<tabs::TabAlert> alert_;
  // Null if there's no sign, or if Windows is set to show no animations: then
  // the sign is always there.
  std::unique_ptr<gfx::ThrobAnimation> animation_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_TABS_TAB_CLASSIC_RECORDING_SIGN_H_
