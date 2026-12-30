// Copyright 2013 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/tabs/tab/classic_recording_sign.h"

#include <utility>

#include "base/time/time.h"
#include "cc/paint/paint_flags.h"
#include "chrome/grit/theme_resources.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/gfx/animation/throb_animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size_conversions.h"
#include "ui/gfx/image/image_skia.h"

namespace {

// All numbers here are the original ones.
constexpr base::TimeDelta kDuration = base::Milliseconds(1000);
constexpr float kIconOnScreenScale = 0.75f;

bool IsRecording(tabs::TabAlert alert) {
  return alert == tabs::TabAlert::kMediaRecording ||
         alert == tabs::TabAlert::kAudioRecording ||
         alert == tabs::TabAlert::kVideoRecording ||
         alert == tabs::TabAlert::kDesktopCapturing;
}

bool IsSign(std::optional<tabs::TabAlert> alert) {
  return alert &&
         (IsRecording(*alert) || *alert == tabs::TabAlert::kTabCapturing);
}

void DrawCentered(gfx::Canvas* canvas,
                  const gfx::ImageSkia& image,
                  const gfx::Rect& bounds,
                  const cc::PaintFlags& flags) {
  canvas->DrawImageInt(image,
                       bounds.x() - (image.width() - bounds.width()) / 2,
                       bounds.y() - (image.height() - bounds.height()) / 2,
                       flags);
}

}  // namespace

// static
bool ClassicRecordingSign::IsUsedFor(std::optional<tabs::TabAlert> alert) {
  return IsSign(alert) && classic::Numbers().tab_recording_sign < 32;
}

ClassicRecordingSign::ClassicRecordingSign(base::RepeatingClosure repaint)
    : repaint_(std::move(repaint)) {}

ClassicRecordingSign::~ClassicRecordingSign() = default;

void ClassicRecordingSign::SetAlert(std::optional<tabs::TabAlert> alert) {
  if (alert == alert_) {
    return;
  }
  alert_ = alert;
  if (!IsSign(alert_)) {
    animation_.reset();
  } else if (!animation_ && gfx::Animation::ShouldRenderRichAnimation()) {
    animation_ = std::make_unique<gfx::ThrobAnimation>(this);
    animation_->SetTweenType(gfx::Tween::EASE_IN_OUT);
    animation_->SetThrobDuration(kDuration);
    animation_->StartThrobbing(-1);
  }
  repaint_.Run();
}

bool ClassicRecordingSign::Paint(gfx::Canvas* canvas,
                                 const gfx::ImageSkia& icon,
                                 const gfx::Rect& icon_bounds) {
  if (!IsUsedFor(alert_)) {
    return false;
  }
  ui::ResourceBundle& bundle = ui::ResourceBundle::GetSharedInstance();
  cc::PaintFlags fading;
  fading.setAntiAlias(true);
  fading.setAlphaf(
      animation_ ? static_cast<float>(animation_->GetCurrentValue()) : 1.0f);

  if (IsRecording(*alert_)) {
    DrawCentered(canvas, icon, icon_bounds, cc::PaintFlags());
    DrawCentered(canvas, *bundle.GetImageSkiaNamed(IDR_CLASSIC_TAB_RECORDING),
                 icon_bounds, fading);
    return true;
  }

  // The screen's lower edge is thicker, that's why the icon is higher by one.
  gfx::Rect small = icon_bounds;
  small.ClampToCenteredSize(
      gfx::ScaleToRoundedSize(icon_bounds.size(), kIconOnScreenScale));
  small.Offset(0, -1);
  canvas->DrawImageInt(icon, 0, 0, icon.width(), icon.height(), small.x(),
                       small.y(), small.width(), small.height(), true);
  DrawCentered(canvas, *bundle.GetImageSkiaNamed(IDR_CLASSIC_TAB_CAPTURE),
               icon_bounds, cc::PaintFlags());
  DrawCentered(canvas, *bundle.GetImageSkiaNamed(IDR_CLASSIC_TAB_CAPTURE_GLOW),
               icon_bounds, fading);
  return true;
}

void ClassicRecordingSign::AnimationProgressed(
    const gfx::Animation* animation) {
  repaint_.Run();
}
