// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/location_bar/classic_location_bar_parts.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "cc/paint/paint_flags.h"
#include "chrome/browser/ui/classic_era/theme_pictures.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/views/page_info/page_info_bubble_view.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "components/strings/grit/components_strings.h"
#include "components/vector_icons/vector_icons.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/insets_f.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/controls/classic_ripple.h"
#include "ui/views/controls/label.h"
#include "ui/views/painter.h"

namespace {

const gfx::ImageSkia& Picture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

// Chrome 5 views had Paint(); in 156 the same job is a views::Background.
class ClassicLocationBarBackground : public views::Background {
 public:
  ClassicLocationBarBackground(SkColor color, bool popup_mode)
      : popup_mode_(popup_mode) {
    set_color(color);
  }

  void Paint(gfx::Canvas* canvas, views::View* view) const override {
    if (classic::Numbers().star_inside_address_bar && !popup_mode_) {
      PaintWholeBar(canvas, view);
      return;
    }
    canvas->TileImageInt(popup_mode_
                             ? Picture(IDR_LOCATIONBG_POPUPMODE_CENTER)
                             : classic::GetTintedPicture(*view, IDR_LOCATIONBG),
                         0, 0, view->width(), view->height());
    gfx::Rect inside = view->GetLocalBounds();
    inside.Inset(gfx::Insets::VH(kClassicPopupVertMargin, 0));
    canvas->FillRect(inside,
                     color().ResolveToSkColor(view->GetColorProvider()));
  }

 private:
  // Chrome 25: with the star inside, the bar has ends of its own.
  void PaintWholeBar(gfx::Canvas* canvas, views::View* view) const {
    // The size of the picture's corners: kBorderRoundCornerHeight and -Width.
    // The rest of it is stretched.
    cc::PaintFlags dark;
    const bool is_dark = classic::GetDarkWindowFlags(*view, &dark);
    if (is_dark) {
      canvas->SaveLayerWithFlags(dark);
    }
    views::Painter::CreateImagePainter(Picture(IDR_ERA25_OMNIBOX_BORDER),
                                       gfx::Insets::VH(5, 4))
        ->Paint(canvas, view->size());
    if (is_dark) {
      canvas->Restore();
    }

    constexpr int kHorizontalEdge = 2;  // kNormalHorizontalEdgeThickness
    constexpr float kCornerRadius = 2;  // kBorderCornerRadius
    gfx::RectF inside(view->GetLocalBounds());
    inside.Inset(gfx::InsetsF::VH(
        classic::Numbers().address_bar_vertical_margin, kHorizontalEdge));
    cc::PaintFlags flags;
    flags.setAntiAlias(true);
    flags.setColor(color().ResolveToSkColor(view->GetColorProvider()));
    canvas->DrawRoundRect(inside, kCornerRadius, flags);
  }

  const bool popup_mode_;
};

// Around the text of the "Search YouTube:" box. Chrome 5: kLeftInset etc.
constexpr int kKeywordLabelInset = 4;
// Chrome 5: kBackgroundYOffset
constexpr int kKeywordBackgroundY = 2;
// Chrome 5: kTabImageYOffset
constexpr int kTabImageY = 4;

std::unique_ptr<views::Label> CreateLabel(const gfx::FontList& font_list,
                                          ui::ColorId color) {
  auto label = std::make_unique<views::Label>(
      std::u16string(), views::Label::CustomFont{font_list});
  label->SetAutoColorReadabilityEnabled(false);
  label->SetSubpixelRenderingEnabled(false);
  label->SetEnabledColor(color);
  // Clicks go through to the address bar.
  label->SetCanProcessEventsWithinSubtree(false);
  return label;
}

}  // namespace

std::unique_ptr<views::Background> CreateClassicLocationBarBackground(
    SkColor color,
    bool popup_mode) {
  return std::make_unique<ClassicLocationBarBackground>(color, popup_mode);
}

// ClassicSecurityImageView ----------------------------------------------------

ClassicSecurityImageView::ClassicSecurityImageView(
    base::RepeatingClosure show_page_info)
    : ImageButton(base::BindRepeating(&ClassicSecurityImageView::ButtonPressed,
                                      base::Unretained(this))),
      show_page_info_(std::move(show_page_info)) {
  SetImageHorizontalAlignment(ALIGN_CENTER);
  SetImageVerticalAlignment(ALIGN_MIDDLE);
  const std::u16string text =
      l10n_util::GetStringUTF16(IDS_TOOLTIP_LOCATION_ICON);
  SetTooltipText(text);
  GetViewAccessibility().SetName(text);
  SetVisible(false);
  views::InstallClassicRipple(this, views::ClassicRippleKind::kPageIcon,
                              kColorLocationBarBackground);
}

ClassicSecurityImageView::~ClassicSecurityImageView() = default;

void ClassicSecurityImageView::SetImageShown(Image image, bool can_have_focus) {
  // Before Chrome 57 or so, only the mouse could use it.
  SetFocusBehavior(can_have_focus &&
                           classic::Numbers().tab_stops_at_address_icons
                       ? FocusBehavior::ALWAYS
                       : FocusBehavior::NEVER);
  SetVisible(image != Image::kNone);
  if (image == image_ || image == Image::kNone) {
    return;
  }
  image_ = image;
  UpdatePicture();
}

void ClassicSecurityImageView::OnThemeChanged() {
  ImageButton::OnThemeChanged();
  UpdatePicture();
}

void ClassicSecurityImageView::UpdatePicture() {
  int id = 0;
  switch (image_) {
    case Image::kNone:
      return;
    case Image::kPage:
      id = IDR_ERA25_LOCATION_BAR_HTTP;
      break;
    case Image::kSearch:
      id = IDR_ERA25_OMNIBOX_SEARCH;
      break;
    case Image::kLock:
      id = IDR_LOCK;
      break;
    case Image::kWarning:
      id = IDR_SECURITY_WARNING;
      break;
    case Image::kInvalid:
      id = IDR_ERA25_OMNIBOX_HTTPS_INVALID;
      break;
    case Image::kProduct:
      id = IDR_PRODUCT_LOGO_16;
      break;
  }
  if (image_ == Image::kProduct) {
    SetImageModel(STATE_NORMAL, ui::ImageModel::FromVectorIcon(
                                    vector_icons::kProductIcon,
                                    SkColorSetRGB(117, 117, 117), 16));
    return;
  }
  // The colored ones keep their color.
  const bool is_colored =
      image_ == Image::kWarning || image_ == Image::kInvalid;
  SetImageModel(
      STATE_NORMAL,
      ui::ImageModel::FromImageSkia(
          is_colored ? Picture(id) : classic::GetWindowIcon(*this, id)));
}

bool ClassicSecurityImageView::OnMousePressed(const ui::MouseEvent& event) {
  ignore_click_ = PageInfoBubbleView::GetShownBubbleType() !=
                  PageInfoBubbleView::BUBBLE_NONE;
  return ImageButton::OnMousePressed(event);
}

void ClassicSecurityImageView::ButtonPressed() {
  if (!std::exchange(ignore_click_, false)) {
    show_page_info_.Run();
  }
}

BEGIN_METADATA(ClassicSecurityImageView)
END_METADATA

// ClassicSecurityLabel --------------------------------------------------------

namespace {
constexpr int kSpaceAfterLine = 4;
}  // namespace

ClassicSecurityLabel::ClassicSecurityLabel(const gfx::FontList& font_list)
    : views::Label(std::u16string(), views::Label::CustomFont{font_list}) {
  SetElideBehavior(gfx::NO_ELIDE);
  SetAutoColorReadabilityEnabled(false);
  SetSubpixelRenderingEnabled(false);
  SetCanProcessEventsWithinSubtree(false);
  SetVisible(false);
}

ClassicSecurityLabel::~ClassicSecurityLabel() = default;

void ClassicSecurityLabel::SetSecurityText(const std::u16string& text,
                                           ui::ColorVariant color) {
  SetText(text);
  SetEnabledColor(color);
  SetVisible(!text.empty());
  const bool has_line = classic::Numbers().has_security_text;
  if (has_line != has_line_) {
    has_line_ = has_line;
    constexpr int kSpaceForLine = 11 + kSpaceAfterLine;
    constexpr int kSpaceAfterIcon = 3;
    // Without this the letters can't have colored edges.
    SetSubpixelRenderingEnabled(has_line);
    if (has_line) {
      SetBackgroundColor(kColorLocationBarBackground);
    }
    SetBorder(has_line ? views::CreateEmptyBorder(gfx::Insets::TLBR(
                             0, kSpaceAfterIcon, 0, kSpaceForLine))
                       : nullptr);
  }
}

void ClassicSecurityLabel::OnPaint(gfx::Canvas* canvas) {
  views::Label::OnPaint(canvas);
  if (has_line_) {
    constexpr int kLineHeight = 16;
    canvas->FillRect(GetMirroredRect(gfx::Rect(width() - 1 - kSpaceAfterLine,
                                               (height() - kLineHeight) / 2, 1,
                                               kLineHeight)),
                     SkColorSetA(SK_ColorBLACK, 0x59));
  }
}

BEGIN_METADATA(ClassicSecurityLabel)
END_METADATA

// ClassicSelectedKeywordView --------------------------------------------------

ClassicSelectedKeywordView::ClassicSelectedKeywordView(
    const gfx::FontList& font_list)
    : full_label_(AddChildView(CreateLabel(font_list, kColorOmniboxText))),
      partial_label_(AddChildView(CreateLabel(font_list, kColorOmniboxText))) {
  SetCanProcessEventsWithinSubtree(false);
  SetVisible(false);
}

ClassicSelectedKeywordView::~ClassicSelectedKeywordView() = default;

void ClassicSelectedKeywordView::SetTexts(const std::u16string& full_text,
                                          const std::u16string& short_text) {
  full_label_->SetText(full_text);
  partial_label_->SetText(short_text);
}

gfx::Size ClassicSelectedKeywordView::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  gfx::Size size = full_label_->GetPreferredSize();
  size.Enlarge(kKeywordLabelInset * 2, 0);
  return size;
}

gfx::Size ClassicSelectedKeywordView::GetMinimumSize() const {
  gfx::Size size = partial_label_->GetPreferredSize();
  size.Enlarge(kKeywordLabelInset * 2, 0);
  return size;
}

void ClassicSelectedKeywordView::Layout(PassKey) {
  const bool at_preferred = width() >= GetPreferredSize().width();
  gfx::Rect inside = GetLocalBounds();
  inside.Inset(gfx::Insets::VH(0, kKeywordLabelInset));
  full_label_->SetBoundsRect(inside);
  partial_label_->SetBoundsRect(inside);
  full_label_->SetVisible(at_preferred);
  partial_label_->SetVisible(!at_preferred);
}

void ClassicSelectedKeywordView::OnPaint(gfx::Canvas* canvas) {
  // Chrome 5: HorizontalPainter: left end, repeated middle, right end.
  const gfx::ImageSkia& left =
      Picture(IDR_LOCATION_BAR_SELECTED_KEYWORD_BACKGROUND_L);
  const gfx::ImageSkia& right =
      Picture(IDR_LOCATION_BAR_SELECTED_KEYWORD_BACKGROUND_R);
  const gfx::ImageSkia& center =
      Picture(IDR_LOCATION_BAR_SELECTED_KEYWORD_BACKGROUND_C);
  const int y = kKeywordBackgroundY;
  canvas->DrawImageInt(left, 0, y);
  canvas->DrawImageInt(right, width() - right.width(), y);
  canvas->TileImageInt(center, left.width(), y,
                       std::max(width() - left.width() - right.width(), 0),
                       center.height());
}

BEGIN_METADATA(ClassicSelectedKeywordView)
END_METADATA

// ClassicKeywordHintView ------------------------------------------------------

ClassicKeywordHintView::ClassicKeywordHintView(const gfx::FontList& font_list)
    : leading_label_(
          AddChildView(CreateLabel(font_list, kColorOmniboxTextDimmed))),
      trailing_label_(
          AddChildView(CreateLabel(font_list, kColorOmniboxTextDimmed))) {
  SetCanProcessEventsWithinSubtree(false);
  SetVisible(false);
}

ClassicKeywordHintView::~ClassicKeywordHintView() = default;

void ClassicKeywordHintView::SetEngineName(const std::u16string& name) {
  // "Press $1 to search $2", cut in two where the picture of the key goes.
  std::vector<size_t> offsets;
  const std::u16string hint = l10n_util::GetStringFUTF16(
      IDS_OMNIBOX_KEYWORD_HINT, std::u16string(), name, &offsets);
  const size_t cut = offsets.empty() ? 0 : offsets.front();
  leading_label_->SetText(hint.substr(0, cut));
  trailing_label_->SetText(hint.substr(cut));
}

gfx::Size ClassicKeywordHintView::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  gfx::Size size = trailing_label_->GetPreferredSize();
  size.Enlarge(leading_label_->GetPreferredSize().width() +
                   Picture(IDR_LOCATION_BAR_KEYWORD_HINT_TAB).width(),
               0);
  return size;
}

gfx::Size ClassicKeywordHintView::GetMinimumSize() const {
  // Only the key.
  return gfx::Size(Picture(IDR_LOCATION_BAR_KEYWORD_HINT_TAB).width(), 0);
}

void ClassicKeywordHintView::Layout(PassKey) {
  const int key_width = Picture(IDR_LOCATION_BAR_KEYWORD_HINT_TAB).width();
  const bool show_labels = width() != key_width;
  leading_label_->SetVisible(show_labels);
  trailing_label_->SetVisible(show_labels);
  if (show_labels) {
    const int leading_width = leading_label_->GetPreferredSize().width();
    leading_label_->SetBounds(0, 0, leading_width, height());
    const int x = leading_width + key_width;
    trailing_label_->SetBounds(x, 0, std::max(width() - x, 0), height());
  }
}

void ClassicKeywordHintView::OnPaint(gfx::Canvas* canvas) {
  canvas->DrawImageInt(
      Picture(IDR_LOCATION_BAR_KEYWORD_HINT_TAB),
      leading_label_->GetVisible() ? leading_label_->width() : 0, kTabImageY);
}

BEGIN_METADATA(ClassicKeywordHintView)
END_METADATA
