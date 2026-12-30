// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/infobars/classic_infobar.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include "cc/paint/paint_flags.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/views/chrome_typography.h"
#include "chrome/browser/ui/views/controls/classic_native_controls.h"
#include "chrome/browser/ui/views/infobars/infobar_view.h"
#include "chrome/grit/theme_resources.h"
#include "third_party/skia/include/core/SkPath.h"
#include "third_party/skia/include/core/SkPathBuilder.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/layer.h"
#include "ui/gfx/animation/slide_animation.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/skia_paint_util.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/background.h"
#include "ui/views/controls/classic_ripple.h"
#include "ui/views/controls/label.h"
#include "ui/views/painter.h"
#include "ui/views/style/typography_provider.h"
#include "ui/views/view_utils.h"

namespace {

using infobars::InfoBarDelegate;

constexpr int kLineHeight = 1;

// Chrome 25: InfoBar::kDefaultArrowTargetHeight and so on.
constexpr int kDefaultArrowHeight = 9;
constexpr int kMaximumArrowHeight = 24;
constexpr int kDefaultArrowHalfWidth = 9;
constexpr int kMaximumArrowHalfWidth = 14;

// Top and bottom.
using Gradient = std::pair<SkColor, SkColor>;

// Chrome 5: InfoBarDelegate::GetInfoBarType() of every bar.
Gradient GetGradient(InfoBarDelegate::InfoBarIdentifier identifier) {
  const classic::EraNumbers& era = classic::Numbers();
  switch (identifier) {
    // Something was done, or you may want something else.
    case InfoBarDelegate::ALTERNATE_NAV_INFOBAR_DELEGATE:
    case InfoBarDelegate::COLLECTED_COOKIES_INFOBAR_DELEGATE:
    case InfoBarDelegate::PAGE_INFO_INFOBAR_DELEGATE:
    case InfoBarDelegate::THEME_INSTALLED_INFOBAR_DELEGATE:
      return {era.info_bar_notice_top_color, era.info_bar_notice_bottom_color};
    // A page or an extension uses something or asks for it. Chrome 5 had this
    // for the bar that asks if a page may know where you are.
    case InfoBarDelegate::CLASSIC_LOCATION_INFOBAR_DELEGATE:
    case InfoBarDelegate::ENABLE_LINK_CAPTURING_INFOBAR_DELEGATE:
    case InfoBarDelegate::EXTENSIONS_WEB_AUTH_FLOW_INFOBAR_DELEGATE:
    case InfoBarDelegate::INCOGNITO_CONNECTABILITY_INFOBAR_DELEGATE:
    case InfoBarDelegate::TAB_SHARING_INFOBAR_DELEGATE:
      return {era.info_bar_permission_top_color,
              era.info_bar_permission_bottom_color};
    // Chrome 25: gray like all that only ask. Chrome 5: yellow, except the one
    // above.
    case InfoBarDelegate::CLASSIC_QUESTION_INFOBAR_DELEGATE:
      if (!era.questions_have_whole_address) {
        return {era.info_bar_permission_top_color,
                era.info_bar_permission_bottom_color};
      }
      return {era.info_bar_warning_top_color,
              era.info_bar_warning_bottom_color};
    default:
      return {era.info_bar_warning_top_color,
              era.info_bar_warning_bottom_color};
  }
}

const ClassicInfoBarArrows* GetArrows(const views::View* infobar) {
  // InfoBarContainerView always has them as its last child.
  const views::View* const container = infobar->parent();
  return container ? views::AsViewClass<ClassicInfoBarArrows>(
                         container->children().back().get())
                   : nullptr;
}

// Chrome 5 and 25: InfoBarBackground.
class ClassicInfoBarBackground : public views::Background {
 public:
  explicit ClassicInfoBarBackground(
      InfoBarDelegate::InfoBarIdentifier identifier)
      : identifier_(identifier) {}

  void Paint(gfx::Canvas* canvas, views::View* view) const override {
    // The arrow is a part of the bar for the colors: they start at its tip.
    const ClassicInfoBarArrows* const arrows = GetArrows(view);
    const int top = arrows ? -arrows->GetArrowHeight(view) : 0;
    auto [top_color, bottom_color] = GetGradient(identifier_);
    const ui::ColorProvider* const colors = view->GetColorProvider();
    SkColor line_color = classic::Numbers().toolbar_line_color;
    if (SkColorGetA(colors->GetColor(kColorClassicDarkWindowIcon)) !=
        SK_AlphaTRANSPARENT) {
      top_color = bottom_color = colors->GetColor(kColorInfoBarBackground);
      line_color = colors->GetColor(kColorToolbarContentAreaSeparator);
    }
    cc::PaintFlags flags;
    flags.setShader(gfx::CreateGradientShader(gfx::Point(0, top),
                                              gfx::Point(0, view->height()),
                                              top_color, bottom_color));
    canvas->DrawRect(view->GetLocalBounds(), flags);
    canvas->FillRect(
        gfx::Rect(0, view->height() - kLineHeight, view->width(), kLineHeight),
        line_color);
  }

 private:
  const InfoBarDelegate::InfoBarIdentifier identifier_;
};

// IDR_INFOBARBUTTON_<state>_TOP_LEFT and the eight others.
#define BUTTON_PICTURES(state)                 \
  {                                            \
      IDR_INFOBARBUTTON_##state##_TOP_LEFT,    \
      IDR_INFOBARBUTTON_##state##_TOP,         \
      IDR_INFOBARBUTTON_##state##_TOP_RIGHT,   \
      IDR_INFOBARBUTTON_##state##_LEFT,        \
      IDR_INFOBARBUTTON_##state##_CENTER,      \
      IDR_INFOBARBUTTON_##state##_RIGHT,       \
      IDR_INFOBARBUTTON_##state##_BOTTOM_LEFT, \
      IDR_INFOBARBUTTON_##state##_BOTTOM,      \
      IDR_INFOBARBUTTON_##state##_BOTTOM_RIGHT}

constexpr std::array<int, 9> kNormalButton = BUTTON_PICTURES(NORMAL);
constexpr std::array<int, 9> kHoverButton = BUTTON_PICTURES(HOVER);
constexpr std::array<int, 9> kPressedButton = BUTTON_PICTURES(PRESSED);

#undef BUTTON_PICTURES

}  // namespace

std::unique_ptr<views::Background> CreateClassicInfoBarBackground(
    InfoBarDelegate::InfoBarIdentifier identifier) {
  return std::make_unique<ClassicInfoBarBackground>(identifier);
}

ui::ImageModel GetClassicInfoBarIcon(const InfoBarDelegate& delegate) {
  int id = 0;
  switch (delegate.GetIdentifier()) {
    case InfoBarDelegate::ALTERNATE_NAV_INFOBAR_DELEGATE:
    case InfoBarDelegate::PAGE_INFO_INFOBAR_DELEGATE:
      id = IDR_INFOBAR_ALT_NAV_URL;
      break;
    case InfoBarDelegate::COLLECTED_COOKIES_INFOBAR_DELEGATE:
      id = IDR_INFOBAR_COOKIE;
      break;
    case InfoBarDelegate::DEFAULT_BROWSER_INFOBAR_DELEGATE:
    case InfoBarDelegate::STARTUP_LAUNCH_INFOBAR_DELEGATE:
      id = IDR_PRODUCT_LOGO_32;
      break;
    case InfoBarDelegate::SESSION_RESTORE_INFOBAR_DELEGATE:
      id = IDR_INFOBAR_RESTORE_SESSION;
      break;
    case InfoBarDelegate::THEME_INSTALLED_INFOBAR_DELEGATE:
      id = IDR_INFOBAR_THEME;
      break;
    default:
      return delegate.GetIcon();
  }
  return ui::ImageModel::FromImageSkia(
      *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id));
}

// ClassicInfoBarButton --------------------------------------------------------

ClassicInfoBarButton::ClassicInfoBarButton(PressedCallback callback,
                                           const std::u16string& text)
    : MdTextButton(std::move(callback), text) {
  if (layer()) {
    // MdTextButton's own see-through layer: the text would lose its ClearType.
    DestroyLayer();
  }
  views::InstallClassicRipple(this, views::ClassicRippleKind::kTextButton,
                              ui::kColorDialogBackground);
  SetAnimateOnStateChange(false);
  SetEnabledTextColors(classic::Numbers().info_bar_windows_buttons
                           ? SK_ColorBLACK
                           : classic::Numbers().info_bar_button_text_color);
  const auto& typography = views::TypographyProvider::Get();
  if (classic::Numbers().info_bar_windows_buttons) {
    label()->SetFontList(typography.GetFont(views::style::CONTEXT_LABEL,
                                            views::style::STYLE_PRIMARY));
    SetCustomPadding(gfx::Insets::VH(3, 10));
    // The same as ClassicNativeButton.
    SetMinSize(gfx::Size(87, 26));
  } else {
    label()->SetFontList(typography.GetFont(CONTEXT_CLASSIC_INFO_BAR,
                                            views::style::STYLE_PRIMARY));
    // Chrome 25: kInfoBarBorderPaddingVertical and
    // TextButtonBorder's kPreferredPaddingHorizontal.
    SetCustomPadding(gfx::Insets::VH(5, 6));
    SetMinSize(gfx::Size());
  }
}

ClassicInfoBarButton::~ClassicInfoBarButton() = default;

void ClassicInfoBarButton::PaintButtonContents(gfx::Canvas* canvas) {
  if (classic::Numbers().info_bar_windows_buttons) {
    PaintClassicNativeButton(canvas, GetLocalBounds(), GetState(), HasFocus());
    return;
  }
  const std::array<int, 9>& pictures =
      GetState() == STATE_PRESSED   ? kPressedButton
      : GetState() == STATE_HOVERED ? kHoverButton
                                    : kNormalButton;
  views::Painter::PaintPainterAt(
      canvas, views::Painter::CreateImageGridPainter(pictures).get(),
      GetLocalBounds());
}

void ClassicInfoBarButton::UpdateBackgroundColor() {
  // PaintButtonContents() paints all of it.
  SetBackground(nullptr);
}

BEGIN_METADATA(ClassicInfoBarButton)
END_METADATA

// ClassicInfoBarArrows --------------------------------------------------------

ClassicInfoBarArrows::ClassicInfoBarArrows() {
  SetPaintToLayer();
  layer()->SetFillsBoundsOpaquely(false);
  SetCanProcessEventsWithinSubtree(false);
}

ClassicInfoBarArrows::~ClassicInfoBarArrows() = default;

void ClassicInfoBarArrows::SetTarget(views::View* target) {
  target_.SetView(target);
  observations_.RemoveAllObservations();
  for (views::View* view = target; view && !view->Contains(this);
       view = view->parent()) {
    observations_.AddObservation(view);
  }
}

void ClassicInfoBarArrows::OnViewBoundsChanged(views::View* observed_view) {
  SchedulePaint();
}

void ClassicInfoBarArrows::OnViewIsDeleting(views::View* observed_view) {
  observations_.RemoveObservation(observed_view);
}

int ClassicInfoBarArrows::GetArrowHeight(const views::View* infobar) const {
  const views::View* const target = target_.view();
  if (!classic::Numbers().has_info_bar_arrow || !target || !target->IsDrawn() ||
      !parent()) {
    return 0;
  }

  // Chrome 25: BrowserView::ToolbarSizeChanged(). The highest arrow that leaves
  // 1 px free under the icon. The icon's picture has 2 empty rows itself.
  constexpr int kIconInternalPadding = 2;
  gfx::Rect icon = target->GetLocalBounds();
  icon.ClampToCenteredSize(target->GetPreferredSize());
  const int icon_bottom =
      views::View::ConvertPointToTarget(target, parent(), icon.bottom_left())
          .y() -
      kIconInternalPadding + 1;
  int height = std::clamp(-icon_bottom - kLineHeight, 0, kMaximumArrowHeight);

  // The size of its area grows evenly while the bar opens.
  const double shown =
      static_cast<const InfoBarView*>(infobar)->animation().GetCurrentValue();
  height = static_cast<int>(height * std::sqrt(shown));
  return height ? height + kLineHeight : 0;
}

void ClassicInfoBarArrows::OnPaint(gfx::Canvas* canvas) {
  const views::View* const target = target_.view();
  if (!target || !parent()) {
    return;
  }
  const float center = views::View::ConvertPointToTarget(
                           target, this, target->GetLocalBounds().CenterPoint())
                           .x() +
                       0.5f;

  for (const views::View* child : parent()->children()) {
    const int height = child == this ? 0 : GetArrowHeight(child);
    if (height <= kLineHeight) {
      continue;
    }
    const auto* const infobar = static_cast<const InfoBarView*>(child);
    const int fill_height = height - kLineHeight;
    // Chrome 25: InfoBar::RecalculateHeights(). Whole numbers on purpose, it
    // only gets wider at the maximum.
    const int half_width =
        infobar->animation().is_animating()
            ? static_cast<int>(
                  std::min(fill_height, kMaximumArrowHalfWidth) *
                  std::sqrt(infobar->animation().GetCurrentValue()))
            : kDefaultArrowHalfWidth +
                  (kMaximumArrowHalfWidth - kDefaultArrowHalfWidth) *
                      ((fill_height - kDefaultArrowHeight) /
                       (kMaximumArrowHeight - kDefaultArrowHeight));

    // Chrome 25: InfoBarView::Layout() and InfoBarBackground::Paint(). The
    // inside covers the line above the bar.
    const int bar_top = child->y() - y();
    const auto triangle = [&](float bottom, int skirt) {
      SkPathBuilder path;
      if (skirt) {
        path.moveTo(center - half_width, bottom + skirt);
        path.lineTo(center - half_width, bottom);
      } else {
        path.moveTo(center - half_width, bottom);
      }
      path.lineTo(center, bottom - fill_height);
      path.lineTo(center + half_width, bottom);
      if (skirt) {
        path.lineTo(center + half_width, bottom + skirt);
        path.close();
      }
      return path.detach();
    };

    const auto [top_color, bottom_color] =
        GetGradient(infobar->GetIdentifier());
    cc::PaintFlags fill;
    fill.setShader(gfx::CreateGradientShader(
        gfx::Point(0, bar_top - height),
        gfx::Point(0, bar_top + child->height()), top_color, bottom_color));
    canvas->DrawPath(triangle(bar_top - kLineHeight, kLineHeight), fill);

    cc::PaintFlags line;
    line.setColor(SkColor{classic::Numbers().toolbar_line_color});
    line.setStyle(cc::PaintFlags::kStroke_Style);
    line.setStrokeWidth(kLineHeight);
    line.setStrokeCap(cc::PaintFlags::kRound_Cap);
    line.setAntiAlias(true);
    canvas->DrawPath(triangle(bar_top - kLineHeight * 0.5f, 0), line);
  }
}

BEGIN_METADATA(ClassicInfoBarArrows)
END_METADATA
