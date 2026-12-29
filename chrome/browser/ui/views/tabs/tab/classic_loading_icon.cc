// Copyright 2015 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/tabs/tab/classic_loading_icon.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "cc/paint/paint_flags.h"
#include "chrome/browser/themes/theme_properties.h"
#include "chrome/grit/theme_resources.h"
#include "third_party/skia/include/core/SkColor.h"
#include "third_party/skia/include/core/SkPathBuilder.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/base/theme_provider.h"
#include "ui/classic/classic_era.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/skia_conversions.h"
#include "ui/gfx/image/image_skia.h"

namespace {

// ---- Pictures, from Chrome 25's Tab::AdvanceLoadingAnimation().

constexpr base::TimeDelta kFrameTime = base::Milliseconds(30);

// ---- Arcs, from Chrome 47's ui/gfx/paint_throbber.cc.

// The most an arc covers, in degrees, and how long it takes to grow that far.
constexpr int kMaxArc = 270;
constexpr base::TimeDelta kArcTime = base::Milliseconds(666);
// Once around while loading, and while waiting.
constexpr base::TimeDelta kLoadingTurn = base::Milliseconds(1568);
constexpr base::TimeDelta kWaitingTurn = base::Milliseconds(1320);
constexpr base::TimeDelta kColorFade = base::Milliseconds(900);
constexpr SkColor kWaitingColor = SkColorSetRGB(0xA6, 0xA6, 0xA6);
constexpr SkColor kLoadingColor = SkColorSetRGB(0x42, 0x85, 0xF4);

// Clockwise, 0 is three o'clock.
struct Arc {
  double start;
  double sweep;
};

void PaintArc(gfx::Canvas* canvas,
              const gfx::Rect& bounds,
              SkColor color,
              const Arc& arc) {
  const float stroke = bounds.width() < 28
                           ? 3.0f - (28 - bounds.width()) / 16.0f
                           : (bounds.width() + 8) / 12.0f;
  gfx::Rect oval = bounds;
  oval.Inset(static_cast<int>(std::ceil(stroke / 2)));
  cc::PaintFlags flags;
  flags.setColor(color);
  flags.setStrokeCap(cc::PaintFlags::kRound_Cap);
  flags.setStrokeWidth(stroke);
  flags.setStyle(cc::PaintFlags::kStroke_Style);
  flags.setAntiAlias(true);
  canvas->DrawPath(SkPathBuilder()
                       .arcTo(gfx::RectToSkRect(oval), arc.start, arc.sweep,
                              /*forceMoveTo=*/true)
                       .detach(),
                   flags);
}

// From twelve o'clock backwards. At most half a circle.
Arc GetWaitingArc(base::TimeDelta elapsed) {
  constexpr int64_t kTwelve = 90;
  const int64_t end =
      kTwelve + static_cast<int64_t>(360 * (elapsed / kWaitingTurn));
  const int64_t start = std::max(end - 180, kTwelve);
  return {static_cast<double>(-end), static_cast<double>(end - start)};
}

double GetArcSize(double progress) {
  return kMaxArc *
         gfx::Tween::CalculateValue(gfx::Tween::FAST_OUT_SLOW_IN, progress);
}

Arc GetLoadingArc(base::TimeDelta elapsed, double start) {
  const int64_t part = elapsed.IntDiv(kArcTime);
  double sweep = GetArcSize((elapsed % kArcTime) / kArcTime);
  if (part % 2 == 0) {
    sweep -= kMaxArc;
  }
  // Never less than 5 degrees.
  constexpr double kMin = 5;
  if (sweep >= 0 && sweep < kMin) {
    start -= kMin - sweep;
    sweep = kMin;
  } else if (sweep <= 0 && sweep > -kMin) {
    start += -kMin - sweep;
    sweep = -kMin;
  }
  // Each time it has grown and shrunk, it goes on where it ended.
  return {start + (part / 2 % 4) * kMaxArc, sweep};
}

// How far the loading arc's time has to be, so that it's as long as the waiting
// one was.
base::TimeDelta GetArcTimeFor(double sweep) {
  for (base::TimeDelta time; time <= kArcTime; time += base::Milliseconds(1)) {
    if (GetArcSize(time / kArcTime) >= sweep) {
      return time + kArcTime;
    }
  }
  return kArcTime;
}

}  // namespace

// static
bool ClassicLoadingIcon::IsUsed() {
  return classic::Numbers().tab_loading_icon != 0;
}

void ClassicLoadingIcon::Paint(gfx::Canvas* canvas,
                               const gfx::Rect& bounds,
                               const ui::ThemeProvider& theme,
                               bool waiting,
                               base::TimeTicks now) {
  if (classic::Numbers().tab_loading_icon < 47) {
    PaintPictures(canvas, bounds, waiting, now);
  } else {
    PaintArcs(canvas, bounds, theme, waiting, now);
  }
}

void ClassicLoadingIcon::Reset() {
  *this = ClassicLoadingIcon();
}

void ClassicLoadingIcon::PaintPictures(gfx::Canvas* canvas,
                                       const gfx::Rect& bounds,
                                       bool waiting,
                                       base::TimeTicks now) {
  ui::ResourceBundle& bundle = ui::ResourceBundle::GetSharedInstance();
  const gfx::ImageSkia& loading_strip =
      *bundle.GetImageSkiaNamed(IDR_CLASSIC_THROBBER);
  const gfx::ImageSkia& waiting_strip =
      *bundle.GetImageSkiaNamed(IDR_CLASSIC_THROBBER_WAITING);
  // Square pictures next to each other, as many as there are.
  const int loading_count =
      std::max(1, loading_strip.width() / loading_strip.height());
  const int waiting_count =
      std::max(1, waiting_strip.width() / waiting_strip.height());

  if (start_.is_null() || waiting != waiting_) {
    // Goes on from about where the arc was. The waiting pictures are the same
    // turn, only slower and the other way around.
    const int ratio = std::max(1, waiting_count / loading_count);
    first_frame_ =
        start_.is_null() ? 0 : std::max(0, loading_count - frame_ / ratio);
    start_ = now;
    waiting_ = waiting;
  }
  const gfx::ImageSkia& strip = waiting ? waiting_strip : loading_strip;
  frame_ = (first_frame_ + (now - start_).IntDiv(kFrameTime)) %
           (waiting ? waiting_count : loading_count);

  // The icon gets narrower on very small tabs.
  const int size = strip.height();
  const int width = std::min(size, bounds.width());
  const int height = std::min(size, bounds.height());
  canvas->DrawImageInt(strip, frame_ * size, 0, width, height,
                       bounds.x() + (bounds.width() - width) / 2,
                       bounds.y() + (bounds.height() - height) / 2, width,
                       height, /*filter=*/false);
}

void ClassicLoadingIcon::PaintArcs(gfx::Canvas* canvas,
                                   const gfx::Rect& bounds,
                                   const ui::ThemeProvider& theme,
                                   bool waiting,
                                   base::TimeTicks now) {
  if (start_.is_null() || waiting != waiting_) {
    waited_ = !waiting && !start_.is_null() ? now - start_ : base::TimeDelta();
    start_ = now;
    waiting_ = waiting;
  }
  const base::TimeDelta elapsed = now - start_;

  // Chrome 66 gave it the shade of the toolbar's icons, so it's light in
  // incognito windows.
  const auto shade = [&](SkColor color) {
    return classic::Numbers().tab_loading_icon < 66
               ? color
               : color_utils::HSLShift(
                     color, theme.GetTint(ThemeProperties::TINT_BUTTONS));
  };

  if (waiting) {
    PaintArc(canvas, bounds, shade(kWaitingColor), GetWaitingArc(elapsed));
    return;
  }
  const Arc last_waiting = GetWaitingArc(waited_);
  const double fade = elapsed < kColorFade ? gfx::Tween::CalculateValue(
                                                 gfx::Tween::LINEAR_OUT_SLOW_IN,
                                                 elapsed / kColorFade)
                                           : 1.0;
  PaintArc(canvas, bounds,
           color_utils::AlphaBlend(shade(kLoadingColor), shade(kWaitingColor),
                                   static_cast<float>(fade)),
           GetLoadingArc(elapsed + GetArcTimeFor(last_waiting.sweep),
                         last_waiting.start + 360 * (elapsed / kLoadingTurn)));
}
