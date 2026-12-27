// Copyright 2013 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_TABS_TAB_CLASSIC_AUDIO_BARS_H_
#define CHROME_BROWSER_UI_VIEWS_TABS_TAB_CLASSIC_AUDIO_BARS_H_

#include <stddef.h>

#include <array>
#include <memory>

#include "base/functional/callback.h"
#include "ui/gfx/animation/animation_delegate.h"

namespace gfx {
class Canvas;
class LinearAnimation;
class Rect;
}  // namespace gfx

// Chrome 27 to 30: three bars that move on the icon of a tab that plays sound
// (TabAudioIndicator in chrome/browser/ui/tabs/tab_audio_indicator.cc there).
// They don't follow the sound, they repeat a few fixed positions.
//
// Chrome 27's cover the whole icon. Later they became small and gray, in the
// icon's corner. `tab_audio_sign` in ui/classic/era_numbers.h says which.
class ClassicAudioBars : public gfx::AnimationDelegate {
 public:
  // Whether the current era has bars, and not the speaker.
  static bool IsUsed();

  // `repaint` is called whenever the bars look different.
  explicit ClassicAudioBars(base::RepeatingClosure repaint);
  ClassicAudioBars(const ClassicAudioBars&) = delete;
  ClassicAudioBars& operator=(const ClassicAudioBars&) = delete;
  ~ClassicAudioBars() override;

  // When it stops, the bars sink away within a second.
  void SetPlaying(bool playing);

  // Chrome 30: draws the bars and keeps their place free, so that the icon
  // that's drawn next with the same `canvas` doesn't cover them.
  void PaintBeforeIcon(gfx::Canvas* canvas, const gfx::Rect& icon_bounds);
  // Chrome 27: draws them over the icon.
  void PaintAfterIcon(gfx::Canvas* canvas, const gfx::Rect& icon_bounds);

 private:
  enum class State { kNone, kPlaying, kEnding };
  using Levels = std::array<int, 3>;

  // gfx::AnimationDelegate:
  void AnimationProgressed(const gfx::Animation* animation) override;
  void AnimationEnded(const gfx::Animation* animation) override;

  // Starts moving to the next position.
  void StartFrame();
  Levels GetLevels() const;

  base::RepeatingClosure repaint_;
  State state_ = State::kNone;
  // Null if Windows is set to show no animations: then the bars stand still.
  std::unique_ptr<gfx::LinearAnimation> animation_;
  size_t frame_ = 0;
  Levels last_levels_ = {};
};

#endif  // CHROME_BROWSER_UI_VIEWS_TABS_TAB_CLASSIC_AUDIO_BARS_H_
