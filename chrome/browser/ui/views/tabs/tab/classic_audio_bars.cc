// Copyright 2013 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/tabs/tab/classic_audio_bars.h"

#include <utility>

#include "base/containers/span.h"
#include "base/time/time.h"
#include "chrome/grit/theme_resources.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/gfx/animation/linear_animation.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/image/image_skia.h"

namespace {

// All numbers here are the original ones. How high each bar is: from 0 to 8 in
// Chrome 27, from 0 to 4 in Chrome 30.
using Frame = std::array<int, 3>;
constexpr auto kTallFrames = std::to_array<Frame>({
    {7, 5, 3},
    {4, 5, 7},
    {4, 2, 5},
    {3, 7, 4},
    {2, 3, 2},
    {3, 4, 3},
});
constexpr auto kSmallFrames = std::to_array<Frame>({
    {1, 1, 1},
    {1, 2, 2},
    {2, 2, 3},
    {3, 3, 2},
    {3, 2, 1},
    {2, 1, 2},
    {1, 2, 3},
    {2, 1, 2},
    {3, 2, 1},
    {3, 2, 1},
    {2, 3, 2},
    {1, 2, 3},
    {2, 1, 2},
});

bool AreTall() {
  return classic::Numbers().tab_audio_sign < 30;
}

base::span<const Frame> Frames() {
  if (AreTall()) {
    return kTallFrames;
  }
  return kSmallFrames;
}

base::TimeDelta FrameDuration() {
  return base::Milliseconds(AreTall() ? 300 : 250);
}

constexpr base::TimeDelta kEndingDuration = base::Milliseconds(1000);
constexpr int kFramesPerSecond = 15;

// The bars' pictures have an empty edge, which overlaps by this much.
constexpr int kOverlap = 1;
constexpr int kLevelHeight = 2;

}  // namespace

// static
bool ClassicAudioBars::IsUsed() {
  return classic::Numbers().tab_audio_sign < 32;
}

ClassicAudioBars::ClassicAudioBars(base::RepeatingClosure repaint)
    : repaint_(std::move(repaint)) {}

ClassicAudioBars::~ClassicAudioBars() = default;

void ClassicAudioBars::SetPlaying(bool playing) {
  if (playing == (state_ == State::kPlaying) ||
      (!playing && state_ == State::kNone)) {
    return;
  }

  if (!gfx::Animation::ShouldRenderRichAnimation()) {
    animation_.reset();
    frame_ = 0;
    state_ = playing ? State::kPlaying : State::kNone;
  } else {
    state_ = playing ? State::kPlaying : State::kEnding;
    animation_ = std::make_unique<gfx::LinearAnimation>(
        kEndingDuration, kFramesPerSecond, this);
    if (playing) {
      StartFrame();
    } else {
      animation_->Start();
    }
  }
  repaint_.Run();
}

void ClassicAudioBars::PaintBeforeIcon(gfx::Canvas* canvas,
                                       const gfx::Rect& icon_bounds) {
  if (state_ == State::kNone || !IsUsed() || AreTall()) {
    return;
  }
  const gfx::ImageSkia& bar =
      *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(
          IDR_AUDIO_EQUALIZER_COLUMN);
  last_levels_ = GetLevels();
  canvas->ClipRect(icon_bounds);
  // From the right to the left. A lower bar is the same picture, moved down.
  int x = icon_bounds.right();
  for (size_t i = last_levels_.size(); i-- > 0;) {
    x -= bar.width();
    if (last_levels_[i] > 0) {
      const gfx::Rect bounds(
          x, icon_bounds.bottom() - last_levels_[i] * kLevelHeight, bar.width(),
          bar.height());
      canvas->DrawImageInt(bar, bounds.x(), bounds.y());
      canvas->ClipRect(bounds, SkClipOp::kDifference);
    }
    x += kOverlap;
  }
}

void ClassicAudioBars::PaintAfterIcon(gfx::Canvas* canvas,
                                      const gfx::Rect& icon_bounds) {
  if (state_ == State::kNone || !IsUsed() || !AreTall()) {
    return;
  }
  const gfx::ImageSkia& bar =
      *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(
          IDR_AUDIO_EQUALIZER_COLUMN_TALL);
  last_levels_ = GetLevels();
  canvas->ClipRect(icon_bounds);
  int x = icon_bounds.x();
  for (int level : last_levels_) {
    canvas->DrawImageInt(bar, x, icon_bounds.bottom() - level * kLevelHeight);
    x += bar.width() - kOverlap;
  }
}

void ClassicAudioBars::AnimationProgressed(const gfx::Animation* animation) {
  if (GetLevels() != last_levels_) {
    repaint_.Run();
  }
}

void ClassicAudioBars::AnimationEnded(const gfx::Animation* animation) {
  if (state_ == State::kPlaying) {
    ++frame_;
    StartFrame();
  } else {
    state_ = State::kNone;
    repaint_.Run();
  }
}

void ClassicAudioBars::StartFrame() {
  // Every time, because the era can have changed.
  animation_->SetDuration(FrameDuration());
  animation_->Start();
}

ClassicAudioBars::Levels ClassicAudioBars::GetLevels() const {
  const base::span<const Frame> frames = Frames();
  Levels levels = frames[frame_ % frames.size()];
  if (animation_) {
    const Levels& next = frames[(frame_ + 1) % frames.size()];
    for (size_t i = 0; i < levels.size(); ++i) {
      levels[i] = animation_->CurrentValueBetween(
          levels[i], state_ == State::kEnding ? 0 : next[i]);
    }
  }
  return levels;
}
