// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/views/controls/classic_ripple.h"

#include <memory>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/scoped_observation.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/class_property.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/color_palette.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/geometry/rrect_f.h"
#include "ui/views/animation/flood_fill_ink_drop_ripple.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/animation/ink_drop_highlight.h"
#include "ui/views/animation/ink_drop_host.h"
#include "ui/views/animation/ink_drop_ripple.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/controls/button/menu_button.h"
#include "ui/views/view.h"
#include "ui/views/view_observer.h"
#include "ui/views/view_utils.h"

namespace views {

namespace {

// Chrome 66: kInkDropVisibleOpacity in ink_drop_host_view.cc, and
// InkDropHighlight.
constexpr float kRippleOpacity = 0.175f;
constexpr float kHighlightOpacity = 0.128f;

// Measured in Chromium 66.
constexpr SkColor kRippleColor = SkColorSetRGB(0x75, 0x75, 0x75);

}  // namespace

class ClassicRipple : public ViewObserver {
 public:
  ClassicRipple(View* host, ClassicRippleKind kind, ui::ColorId background)
      : host_(host), kind_(kind), background_(background) {
    observation_.Observe(host);

    InkDropHost* const ink_drop = InkDrop::Get(host);
    // These buttons paint their own background, it would be hidden behind that.
    ink_drop->SetLayerRegion(kind == ClassicRippleKind::kTextButton
                                 ? LayerRegion::kAbove
                                 : LayerRegion::kBelow);
    ink_drop->SetVisibleOpacity(kRippleOpacity);
    ink_drop->SetHighlightOpacity(kHighlightOpacity);
    // `this` belongs to `host`, and so does the ink drop.
    ink_drop->SetBaseColorCallback(
        base::BindRepeating(&ClassicRipple::GetColor, base::Unretained(this)));
    ink_drop->SetClipCallback(
        base::BindRepeating(&ClassicRipple::GetClip, base::Unretained(this)));
    ink_drop->SetCreateRippleCallback(base::BindRepeating(
        &ClassicRipple::CreateRipple, base::Unretained(this)));
    ink_drop->SetCreateHighlightCallback(base::BindRepeating(
        &ClassicRipple::CreateHighlight, base::Unretained(this)));
    const bool highlight = kind == ClassicRippleKind::kBookmark ||
                           kind == ClassicRippleKind::kAddressBarIcon ||
                           kind == ClassicRippleKind::kPageIcon;
    if (kind == ClassicRippleKind::kAroundIcon) {
      InkDrop::UseInkDropForSquareRipple(ink_drop, highlight);
    } else {
      InkDrop::UseInkDropForFloodFillRipple(ink_drop, highlight,
                                            /*highlight_on_focus=*/false,
                                            /*show_highlight_on_ripple=*/
                                            highlight);
    }
    Update();
  }
  ClassicRipple(const ClassicRipple&) = delete;
  ClassicRipple& operator=(const ClassicRipple&) = delete;
  ~ClassicRipple() override = default;

  void SetAllowed(bool allowed) {
    is_allowed_ = allowed;
    Update();
  }

  void Update() {
    const Button* const button = AsViewClass<Button>(host_.get());
    const bool is_on =
        classic::Numbers().has_ripples && is_allowed_ &&
        !(button && button->GetState() == Button::STATE_DISABLED);
    const auto mode =
        is_on ? InkDropHost::InkDropMode::ON : InkDropHost::InkDropMode::OFF;
    // Setting it also ends a ripple that's still running.
    if (InkDrop::Get(host_)->GetMode() != mode) {
      InkDrop::Get(host_)->SetMode(mode);
    }
  }

  // ViewObserver:
  void OnViewThemeChanged(View* observed_view) override { Update(); }
  void OnViewIsDeleting(View* observed_view) override {
    // The ink drop can be gone already: ~LabelButton() removes it.
    observation_.Reset();
    host_ = nullptr;
  }

 private:
  SkColor GetColor() const {
    if (kind_ == ClassicRippleKind::kTextButton) {
      // White on the blue button.
      const LabelButton* const button = AsViewClass<LabelButton>(host_.get());
      return button && !color_utils::IsDark(button->GetCurrentTextColor())
                 ? SK_ColorWHITE
                 : kRippleColor;
    }
    const ui::ColorProvider* const colors = host_->GetColorProvider();
    return colors && color_utils::IsDark(colors->GetColor(background_))
               ? SK_ColorWHITE
               : kRippleColor;
  }

  // Chrome 66: kInkDropInsets in bookmark_bar_view.cc.
  gfx::Insets GetInsets() const {
    switch (kind_) {
      case ClassicRippleKind::kBookmark:
        return gfx::Insets::VH(1, 0);
      case ClassicRippleKind::kPageIcon:
        // Chrome 66's button was 24 x 24 px. Ours keeps Chrome 5's size.
        return gfx::Insets::TLBR(-1, -4, 1, -1);
      default:
        return gfx::Insets();
    }
  }

  gfx::Rect GetIconBounds() const {
    return host_->GetMirroredRect(host_->GetContentsBounds());
  }

  gfx::RRectF GetClip() const {
    if (kind_ == ClassicRippleKind::kAroundIcon) {
      // Chrome 66 didn't cut the spot off at the edge of the button.
      gfx::Rect bounds = GetIconBounds();
      bounds.ClampToCenteredSize(gfx::Size());
      bounds.Outset(
          InkDropHost::GetLargeSize(InkDropHost::kDefaultSquareInkDropSize)
              .width());
      return gfx::RRectF(gfx::RectF(bounds));
    }
    gfx::Rect bounds = host_->GetLocalBounds();
    bounds.Inset(GetInsets());
    return gfx::RRectF(gfx::RectF(bounds),
                       kind_ == ClassicRippleKind::kAddressBarIcon ||
                               kind_ == ClassicRippleKind::kPageIcon
                           ? 0
                           : 2);
  }

  std::unique_ptr<InkDropRipple> CreateRipple() const {
    InkDropHost* const ink_drop = InkDrop::Get(host_);
    if (kind_ == ClassicRippleKind::kAroundIcon) {
      return ink_drop->CreateSquareRipple(GetIconBounds().CenterPoint());
    }
    return std::make_unique<FloodFillInkDropRipple>(
        ink_drop, host_->size(), GetInsets(),
        ink_drop->GetInkDropCenterBasedOnLastEvent(), GetColor(),
        kRippleOpacity);
  }

  std::unique_ptr<InkDropHighlight> CreateHighlight() const {
    gfx::RectF bounds(host_->GetLocalBounds());
    bounds.Inset(gfx::InsetsF(GetInsets()));
    auto highlight = std::make_unique<InkDropHighlight>(
        bounds.size(), 0, bounds.CenterPoint(), GetColor());
    highlight->set_visible_opacity(kHighlightOpacity);
    return highlight;
  }

  raw_ptr<View> host_;
  const ClassicRippleKind kind_;
  const ui::ColorId background_;
  bool is_allowed_ = true;
  base::ScopedObservation<View, ViewObserver> observation_{this};
};

}  // namespace views

DEFINE_UI_CLASS_PROPERTY_TYPE(views::ClassicRipple*)

namespace views {

namespace {
DEFINE_OWNED_UI_CLASS_PROPERTY_KEY(ClassicRipple, kClassicRippleKey)
}  // namespace

void InstallClassicRipple(View* host,
                          ClassicRippleKind kind,
                          ui::ColorId background) {
  if (host->GetProperty(kClassicRippleKey)) {
    UpdateClassicRipple(host);
    return;
  }
  // The controller of menu buttons starts the ripple itself.
  Button* const button = AsViewClass<Button>(host);
  if (button && kind != ClassicRippleKind::kAddressBarIcon &&
      !IsViewClass<MenuButton>(host)) {
    button->SetHasInkDropActionOnClick(true);
  }
  host->SetProperty(kClassicRippleKey,
                    std::make_unique<ClassicRipple>(host, kind, background));
}

void UpdateClassicRipple(View* host) {
  if (ClassicRipple* const ripple = host->GetProperty(kClassicRippleKey)) {
    ripple->Update();
  } else {
    InkDrop::Get(host)->SetMode(InkDropHost::InkDropMode::OFF);
  }
}

void SetClassicRippleAllowed(View* host, bool allowed) {
  if (ClassicRipple* const ripple = host->GetProperty(kClassicRippleKey)) {
    ripple->SetAllowed(allowed);
  }
}

}  // namespace views
