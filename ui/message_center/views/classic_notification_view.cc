// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/message_center/views/classic_notification_view.h"

#include <algorithm>
#include <string_view>
#include <utility>

#include "base/functional/bind.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "components/url_formatter/elide_url.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "ui/base/cursor/cursor.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/classic/look.h"
#include "ui/classic/translations.h"
#include "ui/compositor/layer.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/image/image_skia_operations.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/gfx/shadow_value.h"
#include "ui/gfx/skia_paint_util.h"
#include "ui/gfx/text_elider.h"
#include "ui/gfx/text_utils.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/message_center/message_center.h"
#include "ui/message_center/public/cpp/notification.h"
#include "ui/message_center/vector_icons.h"
#include "ui/resources/grit/ui_resources.h"
#include "ui/strings/grit/ui_strings.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/focus_ring.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/painter.h"
#include "ui/views/widget/widget.h"

namespace message_center {

namespace {

// balloon_collection_win.cc, message_popup_collection.cc
constexpr ClassicNotificationPlace kPlace5 = {302, 5, 10, 5, true};
constexpr ClassicNotificationPlace kPlace25 = {308, 2, 3, 0, true};
constexpr ClassicNotificationPlace kPlace47 = {364, 10, 10, 10, false};
constexpr ClassicNotificationPlace kPlace66 = {368, 10, 10, 10, false};

// The page in a balloon.
constexpr int kBalloonPageWidth = 300;
constexpr int kBalloonPageMinHeight = 24;

// What's inside a card, from message_center_style.h.
constexpr int kCardWidth = 360;
constexpr int kCardIconSize = 80;
constexpr int kCardSmallIconSize = 40;
constexpr int kCardTextLeft = kCardIconSize + 16;
constexpr int kCardTextRight = 21;
constexpr int kCardTitleLineHeight = 20;
constexpr int kCardMessageLineHeight = 18;
constexpr int kCardButtonHeight = 38;
constexpr int kCardButtonPadding = 16;
constexpr int kCardImageMaxHeight = 240;
constexpr int kProgressBarHeight = 5;

constexpr SkColor kCardTextColor = SkColorSetRGB(0x33, 0x33, 0x33);
constexpr SkColor kCardContextColor = SkColorSetRGB(0x7f, 0x7f, 0x7f);
constexpr SkColor kCardIconBackground = SkColorSetRGB(0xf5, 0xf5, 0xf5);
constexpr SkColor kCardImageBackground = SkColorSetRGB(0x22, 0x22, 0x22);
constexpr SkColor kCardButtonLine = SkColorSetRGB(234, 234, 234);
constexpr SkColor kCardButtonHover = SkColorSetRGB(243, 243, 243);

constexpr SkColor kBarColor25 = SkColorSetRGB(245, 245, 245);
constexpr SkColor kBarTextColor25 = SkColorSetRGB(125, 125, 125);
constexpr SkColor kBarLineColor25 = SkColorSetRGB(180, 180, 180);

enum MenuCommand { kDisable = 1, kSettings = 2 };

const gfx::ImageSkia& GetPicture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

// ClickOnSettingsButton() doesn't do it for sites, since today's popups have
// their settings inside.
void OpenSettings(const std::string& id) {
  Notification* const notification =
      MessageCenter::Get()->FindNotificationById(id);
  if (scoped_refptr<NotificationDelegate> delegate =
          notification ? notification->delegate() : nullptr) {
    delegate->SettingsClick();
  }
}

// "from $1"
std::u16string GetText(std::string_view english,
                       const std::u16string& value = std::u16string()) {
  const std::u16string text =
      base::UTF8ToUTF16(classic::TranslatePageText(english));
  return value.empty() ? text
                       : base::ReplaceStringPlaceholders(text, value, nullptr);
}

// Room for the shadow or the line around it.
gfx::Insets GetOutside(int style) {
  switch (style) {
    case 5:
      return gfx::Insets(1);
    case 25:
      return gfx::Insets::TLBR(2, 4, 6, 4);
    case 47:
      return gfx::Insets::TLBR(1, 2, 3, 2);
    default:
      return gfx::Insets::TLBR(2, 4, 6, 4);
  }
}

// The bar of a balloon.
int GetBarHeight(int style) {
  return 22;
}

gfx::FontList GetPageFont(int size, gfx::Font::Weight weight) {
  return gfx::FontList({"Arial"}, gfx::Font::NORMAL, size, weight);
}

// A button that's only a picture, or a text and a picture.
class BarButton : public views::Button {
  METADATA_HEADER(BarButton, views::Button)

 public:
  BarButton(PressedCallback callback,
            const std::u16string& name,
            gfx::ImageSkia normal,
            gfx::ImageSkia hovered,
            gfx::ImageSkia pressed)
      : Button(std::move(callback)),
        normal_(std::move(normal)),
        hovered_(std::move(hovered)),
        pressed_(std::move(pressed)) {
    SetAnimateOnStateChange(false);
    SetFocusBehavior(FocusBehavior::ACCESSIBLE_ONLY);
    GetViewAccessibility().SetName(name);
  }

  // Also shows its name, in white.
  void ShowText() { shows_text_ = true; }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    const gfx::ImageSkia& picture = GetState() == STATE_PRESSED   ? pressed_
                                    : GetState() == STATE_HOVERED ? hovered_
                                                                  : normal_;
    int x = (width() - picture.width()) / 2;
    if (shows_text_) {
      constexpr int kBetween = 5;
      const std::u16string text(GetViewAccessibility().GetCachedName());
      const gfx::FontList& font =
          ui::ResourceBundle::GetSharedInstance().GetFontList(
              ui::ResourceBundle::SmallFont);
      const int text_width = gfx::GetStringWidth(text, font);
      x = (width() - text_width - kBetween - picture.width()) / 2;
      canvas->DrawStringRect(
          text, font,
          GetState() == STATE_NORMAL ? SK_ColorWHITE : SK_ColorDKGRAY,
          gfx::Rect(x, 0, text_width + 1, height()));
      x += text_width + kBetween;
    }
    canvas->DrawImageInt(picture, x, (height() - picture.height()) / 2);
  }

 private:
  const gfx::ImageSkia normal_;
  const gfx::ImageSkia hovered_;
  const gfx::ImageSkia pressed_;
  bool shows_text_ = false;
};

BEGIN_METADATA(BarButton)
END_METADATA

// notification_button.cc: a whole row under the text.
class RowButton : public views::Button {
  METADATA_HEADER(RowButton, views::Button)

 public:
  RowButton(PressedCallback callback,
            const std::u16string& title,
            gfx::ImageSkia icon)
      : Button(std::move(callback)), icon_(std::move(icon)) {
    SetAnimateOnStateChange(false);
    GetViewAccessibility().SetName(title);
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    canvas->DrawColor(GetState() == STATE_HOVERED || GetState() == STATE_PRESSED
                          ? kCardButtonHover
                          : SK_ColorWHITE);
    canvas->FillRect(gfx::Rect(0, 0, width(), 1), kCardButtonLine);
    gfx::Rect rest(0, 1, width(), height() - 1);
    rest.Inset(gfx::Insets::VH(0, kCardButtonPadding));
    if (!icon_.isNull()) {
      constexpr int kIconSize = 16;
      canvas->DrawImageInt(icon_, 0, 0, icon_.width(), icon_.height(), rest.x(),
                           rest.CenterPoint().y() - kIconSize / 2, kIconSize,
                           kIconSize, /*filter=*/true);
      rest.Inset(gfx::Insets::TLBR(0, kIconSize + kCardButtonPadding, 0, 0));
    }
    canvas->DrawStringRect(
        std::u16string(GetViewAccessibility().GetCachedName()), gfx::FontList(),
        kCardTextColor, rest);
  }

 private:
  const gfx::ImageSkia icon_;
};

BEGIN_METADATA(RowButton)
END_METADATA

class OldProgressBar : public views::View {
  METADATA_HEADER(OldProgressBar, views::View)

 public:
  explicit OldProgressBar(int percent) : percent_(percent) {}

  void OnPaint(gfx::Canvas* canvas) override {
    cc::PaintFlags flags;
    flags.setAntiAlias(true);
    flags.setColor(SkColorSetRGB(216, 216, 216));
    gfx::RectF bar(GetLocalBounds());
    canvas->DrawRoundRect(bar, 3, flags);
    bar.set_width(bar.width() * percent_ / 100);
    if (bar.width() >= 1) {
      flags.setColor(SkColorSetRGB(120, 120, 120));
      canvas->DrawRoundRect(bar, 3, flags);
    }
  }

 private:
  const int percent_;
};

BEGIN_METADATA(OldProgressBar)
END_METADATA

// What's drawn over the page of a balloon: the line around it and the bar.
class BalloonFrame : public views::View {
  METADATA_HEADER(BalloonFrame, views::View)

 public:
  explicit BalloonFrame(int style) : style_(style) {
    SetPaintToLayer();
    layer()->SetFillsBoundsOpaquely(false);
    if (style == 5) {
      // The corners in the pictures are 3 pixels.
      border_ = views::Painter::CreateImagePainter(
          GetPicture(IDR_CLASSIC_BALLOON_FRAME), gfx::Insets(3));
      shelf_ = views::Painter::CreateImagePainter(
          GetPicture(IDR_CLASSIC_BALLOON_SHELF), gfx::Insets(3));
    } else {
      border_ = views::Painter::CreateImagePainter(
          GetPicture(IDR_CLASSIC_NOTIFICATION_FRAME), gfx::Insets(10));
    }
  }

  void OnPaint(gfx::Canvas* canvas) override {
    if (style_ == 5) {
      constexpr int kShelfOverlap = 3;
      const int page_height = height() - GetBarHeight(style_);
      views::Painter::PaintPainterAt(canvas, border_.get(),
                                     gfx::Rect(width(), page_height));
      views::Painter::PaintPainterAt(canvas, shelf_.get(),
                                     gfx::Rect(0, page_height - kShelfOverlap,
                                               width(), GetBarHeight(style_)));
      return;
    }
    gfx::Rect bar = GetLocalBounds();
    bar.Inset(GetOutside(style_));
    bar.set_height(GetBarHeight(style_));
    cc::PaintFlags flags;
    flags.setAntiAlias(true);
    flags.setColor(kBarColor25);
    constexpr SkScalar kRadius = 4;
    const SkVector radii[4] = {
        {kRadius, kRadius}, {kRadius, kRadius}, {0, 0}, {0, 0}};
    SkRRect shape;
    shape.setRectRadii(gfx::RectToSkRect(bar), radii);
    canvas->sk_canvas()->drawRRect(shape, flags);
    canvas->FillRect(gfx::Rect(bar.x(), bar.bottom(), bar.width(), 1),
                     kBarLineColor25);
    views::Painter::PaintPainterAt(canvas, border_.get(), GetLocalBounds());
  }

 private:
  const int style_;
  std::unique_ptr<views::Painter> border_;
  std::unique_ptr<views::Painter> shelf_;
};

BEGIN_METADATA(BalloonFrame)
END_METADATA

gfx::ImageSkia Resize(const gfx::ImageSkia& image, int size) {
  if (image.isNull() || image.size() == gfx::Size(size, size)) {
    return image;
  }
  return gfx::ImageSkiaOperations::CreateResizedImage(
      image, skia::ImageOperations::RESIZE_BEST, gfx::Size(size, size));
}

}  // namespace

const ClassicNotificationPlace* GetClassicNotificationPlace() {
  switch (classic::GetNotificationStyle()) {
    case 0:
      return nullptr;
    case 5:
      return &kPlace5;
    case 25:
      return &kPlace25;
    case 47:
      return &kPlace47;
    default:
      return &kPlace66;
  }
}

ClassicNotificationView::ClassicNotificationView(
    const Notification& notification,
    int style)
    : MessageView(notification),
      style_(style == 5 || style == 25 || style == 47 ? style : 66) {
  // Not the shadow of today.
  SetBorder(nullptr);
  views::FocusRing::Remove(this);
  CreateParts(notification);
}

ClassicNotificationView::~ClassicNotificationView() = default;

void ClassicNotificationView::UpdateWithNotification(
    const Notification& notification) {
  MessageView::UpdateWithNotification(notification);
  CreateParts(notification);
  PreferredSizeChanged();
  InvalidateLayout();
  SchedulePaint();
}

NotificationControlButtonsView* ClassicNotificationView::GetControlButtonsView()
    const {
  return nullptr;
}

void ClassicNotificationView::UpdateBackgroundPainter() {
  SetBackground(nullptr);
}

void ClassicNotificationView::OnPaint(gfx::Canvas* canvas) {
  if (IsBalloon()) {
    return;
  }
  gfx::Rect card = GetLocalBounds();
  card.Inset(GetOutside(style_));
  cc::PaintFlags flags;
  flags.setColor(SK_ColorWHITE);
  if (style_ == 47) {
    flags.setLooper(gfx::CreateShadowDrawLooper({gfx::ShadowValue(
        gfx::Vector2d(0, 1), 4, SkColorSetA(SK_ColorBLACK, 0x4C))}));
  } else {
    // Elevation 2 of Material Design 1: ShadowDetails::Get(2, 0).
    flags.setLooper(gfx::CreateShadowDrawLooper(
        {gfx::ShadowValue(gfx::Vector2d(0, 2), 4,
                          SkColorSetA(SK_ColorBLACK, 0x3D)),
         gfx::ShadowValue(gfx::Vector2d(0, 0), 4,
                          SkColorSetA(SK_ColorBLACK, 0x1F))}));
  }
  canvas->DrawRect(card, flags);
}

void ClassicNotificationView::OnThemeChanged() {
  MessageView::OnThemeChanged();
  // The icon may need the theme's colors.
  if (const Notification* notification =
          MessageCenter::Get()->FindNotificationById(notification_id())) {
    CreateParts(*notification);
    InvalidateLayout();
  }
}

ui::Cursor ClassicNotificationView::GetCursor(const ui::MouseEvent& event) {
  // Balloons had the cursor of their page.
  return IsBalloon() ? MessageView::GetCursor(event)
                     : ui::Cursor(ui::mojom::CursorType::kHand);
}

gfx::Size ClassicNotificationView::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  const ClassicNotificationPlace& place = style_ == 5    ? kPlace5
                                          : style_ == 25 ? kPlace25
                                          : style_ == 47 ? kPlace47
                                                         : kPlace66;
  return gfx::Size(place.width, PlaceParts(/*apply=*/false));
}

void ClassicNotificationView::Layout(PassKey) {
  PlaceParts(/*apply=*/true);
}

void ClassicNotificationView::ExecuteCommand(int command_id, int event_flags) {
  // Both can delete `this`.
  if (command_id == kDisable) {
    const std::string id = notification_id();
    DisableNotification();
    MessageCenter::Get()->RemoveNotification(id, /*by_user=*/true);
  } else if (command_id == kSettings) {
    OpenSettings(notification_id());
  }
}

views::Label* ClassicNotificationView::AddLabel(const std::u16string& text,
                                                const gfx::FontList& font,
                                                SkColor color,
                                                int max_lines) {
  auto label = std::make_unique<views::Label>(
      text, views::Label::CustomFont{.font_list = font});
  label->SetHorizontalAlignment(gfx::ALIGN_TO_HEAD);
  label->SetAutoColorReadabilityEnabled(false);
  label->SetEnabledColor(color);
  label->SetBackgroundColor(SK_ColorWHITE);
  label->SetMultiLine(true);
  label->SetAllowCharacterBreak(true);
  label->SetMaxLines(max_lines);
  // Otherwise lines are as high as in today's design. Blink's had 16 pixels.
  constexpr int kBalloonLineHeight = 16;
  label->SetLineHeight(IsBalloon()
                           ? std::max(font.GetHeight(), kBalloonLineHeight)
                           : font.GetHeight());
  label->SetCanProcessEventsWithinSubtree(false);
  return page_->AddChildView(std::move(label));
}

void ClassicNotificationView::CreateParts(const Notification& notification) {
  // The menu can be for one that's changing.
  menu_runner_.reset();
  icon_background_ = nullptr;
  icon_ = nullptr;
  title_ = nullptr;
  message_ = nullptr;
  context_ = nullptr;
  progress_ = nullptr;
  image_ = nullptr;
  action_buttons_.clear();
  source_ = nullptr;
  options_ = nullptr;
  close_ = nullptr;
  page_ = nullptr;
  frame_ = nullptr;
  RemoveAllChildViews();

  has_settings_ = notification.should_show_settings_button();
  source_text_ = notification.display_source();
  if (notification.origin_url().is_valid() &&
      !notification.origin_url().is_empty()) {
    source_text_ = style_ == 5
                       ? base::UTF8ToUTF16(notification.origin_url().spec())
                       : url_formatter::FormatUrlForSecurityDisplay(
                             notification.origin_url(),
                             url_formatter::SchemeDisplay::OMIT_HTTP_AND_HTTPS);
  }

  page_ = AddChildView(std::make_unique<views::View>());
  page_->SetPaintToLayer();
  page_->layer()->SetFillsBoundsOpaquely(true);
  page_->SetBackground(views::CreateSolidBackground(SK_ColorWHITE));

  // Icon.
  const int icon_size = style_ == 5    ? 48
                        : style_ == 25 ? 32
                        : style_ == 47 ? kCardSmallIconSize
                                       : kCardIconSize;
  gfx::ImageSkia icon;
  if (notification.icon().IsImage()) {
    icon = notification.icon().GetImage().AsImageSkia();
  } else if (!notification.icon().IsEmpty() && GetWidget()) {
    icon = notification.icon().Rasterize(GetColorProvider());
  } else if (!notification.icon().IsEmpty()) {
    // The height is asked for before there is a window, so keep its place.
    SkBitmap empty;
    empty.allocN32Pixels(icon_size, icon_size);
    empty.eraseColor(SK_ColorTRANSPARENT);
    icon = gfx::ImageSkia::CreateFrom1xBitmap(empty);
  }
  if (!icon.isNull() &&
      (style_ == 47 || (style_ == 66 && std::max(icon.width(), icon.height()) <
                                            kCardIconSize))) {
    // Behind icons that don't fill their place.
    icon_background_ = page_->AddChildView(std::make_unique<views::View>());
    icon_background_->SetBackground(
        views::CreateSolidBackground(kCardIconBackground));
  }
  if (!icon.isNull()) {
    icon_ = page_->AddChildView(std::make_unique<views::ImageView>());
    int size = icon_size;
    if (style_ == 66 && std::max(icon.width(), icon.height()) < kCardIconSize) {
      size = std::max(icon.width(), icon.height());
    }
    icon_->SetImage(ui::ImageModel::FromImageSkia(Resize(icon, size)));
    icon_->SetCanProcessEventsWithinSubtree(false);
  }

  // Texts. Lists became one text.
  std::u16string message = notification.message();
  if (!notification.items().empty()) {
    message.clear();
    for (const NotificationItem& item : notification.items()) {
      if (!message.empty()) {
        message += u"\n";
      }
      message += item.title() + u"  " + item.message();
    }
  }
  if (IsBalloon()) {
    if (!notification.title().empty()) {
      title_ =
          AddLabel(notification.title(),
                   GetPageFont(style_ == 5 ? 16 : 13, gfx::Font::Weight::BOLD),
                   SK_ColorBLACK, /*max_lines=*/4);
    }
    if (!message.empty()) {
      message_ = AddLabel(message, GetPageFont(13, gfx::Font::Weight::NORMAL),
                          SK_ColorBLACK, /*max_lines=*/style_ == 5 ? 6 : 9);
    }
  } else {
    if (!notification.title().empty()) {
      title_ = AddLabel(notification.title(),
                        gfx::FontList().DeriveWithSizeDelta(2), kCardTextColor,
                        /*max_lines=*/2);
    }
    if (!message.empty()) {
      message_ = AddLabel(message, gfx::FontList(), kCardTextColor,
                          /*max_lines=*/5);
    }
    const std::u16string context = notification.UseOriginAsContextMessage()
                                       ? source_text_
                                       : notification.context_message();
    if (!context.empty()) {
      context_ = AddLabel(context, gfx::FontList(), kCardContextColor,
                          /*max_lines=*/1);
      context_->SetMultiLine(false);
      context_->SetElideBehavior(notification.UseOriginAsContextMessage()
                                     ? gfx::ELIDE_HEAD
                                     : gfx::ELIDE_TAIL);
    }
    // Less of the message if there's a lot of the rest.
    if (message_) {
      const bool has_image = !notification.image().IsEmpty();
      const int title_lines =
          title_ ? title_->GetHeightForWidth(kCardWidth - kCardTextLeft -
                                             kCardTextRight) /
                       std::max(1, title_->font_list().GetHeight())
                 : 0;
      message_->SetMaxLines(
          std::max(1, (has_image ? (context_ ? 1 : 2) : 5) -
                          std::max(0, title_lines - 1) * (has_image ? 1 : 2)));
    }
    if (notification.type() == NOTIFICATION_TYPE_PROGRESS) {
      progress_ = page_->AddChildView(std::make_unique<OldProgressBar>(
          std::clamp(notification.progress(), 0, 100)));
    }
    if (!notification.image().IsEmpty()) {
      const gfx::ImageSkia image = notification.image().AsImageSkia();
      image_ = page_->AddChildView(std::make_unique<views::ImageView>());
      image_->SetImage(ui::ImageModel::FromImageSkia(image));
      image_->SetBackground(views::CreateSolidBackground(kCardImageBackground));
      image_->SetCanProcessEventsWithinSubtree(false);
      image_size_ = image.size();
      if (!image_size_.IsEmpty()) {
        const float scale = std::min(
            static_cast<float>(kCardWidth) / image_size_.width(),
            static_cast<float>(kCardImageMaxHeight) / image_size_.height());
        image_size_ = gfx::ScaleToRoundedSize(image_size_, scale);
      }
      image_->SetImageSize(image_size_);
    }
  }

  if (IsBalloon()) {
    frame_ = AddChildView(std::make_unique<BalloonFrame>(style_));
  }
  views::View* const bar = frame_ ? frame_.get() : page_.get();

  // Buttons that the site made. Balloons had none, but some do nothing without.
  for (size_t i = 0; i < notification.buttons().size(); ++i) {
    const ButtonInfo& info = notification.buttons()[i];
    action_buttons_.push_back(bar->AddChildView(std::make_unique<RowButton>(
        base::BindRepeating(
            [](const std::string& id, int index) {
              MessageCenter::Get()->ClickOnNotificationButton(id, index);
            },
            notification.id(), static_cast<int>(i)),
        info.title,
        info.icon.IsEmpty() ? gfx::ImageSkia() : info.icon.AsImageSkia())));
  }

  // What's around it.
  if (IsBalloon()) {
    auto source = std::make_unique<views::Label>(
        style_ == 5 ? GetText("from $1", source_text_) : source_text_,
        views::Label::CustomFont{
            .font_list = ui::ResourceBundle::GetSharedInstance().GetFontList(
                ui::ResourceBundle::SmallFont)});
    source->SetHorizontalAlignment(gfx::ALIGN_TO_HEAD);
    source->SetAutoColorReadabilityEnabled(false);
    source->SetEnabledColor(style_ == 5 ? SK_ColorWHITE : kBarTextColor25);
    source->SetBackgroundColor(style_ == 5 ? SkColorSetRGB(76, 140, 217)
                                           : kBarColor25);
    source->SetCanProcessEventsWithinSubtree(false);
    source_ = bar->AddChildView(std::move(source));
  }

  const auto close = base::BindRepeating(
      &ClassicNotificationView::OnCloseButtonPressed, base::Unretained(this));
  const std::u16string close_name = l10n_util::GetStringUTF16(
      IDS_MESSAGE_CENTER_CLOSE_NOTIFICATION_BUTTON_ACCESSIBLE_NAME);
  const std::u16string settings_name = l10n_util::GetStringUTF16(
      IDS_MESSAGE_NOTIFICATION_SETTINGS_BUTTON_ACCESSIBLE_NAME);
  const auto menu = base::BindRepeating(&ClassicNotificationView::ShowMenu,
                                        base::Unretained(this));
  if (style_ == 5) {
    auto options = std::make_unique<BarButton>(
        menu, GetText("Options"), GetPicture(IDR_CLASSIC_BALLOON_OPTIONS_ARROW),
        GetPicture(IDR_CLASSIC_BALLOON_OPTIONS_ARROW_H),
        GetPicture(IDR_CLASSIC_BALLOON_OPTIONS_ARROW_H));
    options->ShowText();
    options_ = bar->AddChildView(std::move(options));
    auto dismiss = std::make_unique<BarButton>(
        close, GetText("Dismiss"), GetPicture(IDR_CLASSIC_BALLOON_CLOSE),
        GetPicture(IDR_CLASSIC_BALLOON_CLOSE_H),
        GetPicture(IDR_CLASSIC_BALLOON_CLOSE_H));
    dismiss->ShowText();
    close_ = bar->AddChildView(std::move(dismiss));
  } else if (style_ == 25) {
    options_ = bar->AddChildView(std::make_unique<BarButton>(
        menu, settings_name, GetPicture(IDR_CLASSIC_NOTIFICATION_WRENCH),
        GetPicture(IDR_CLASSIC_NOTIFICATION_WRENCH_H),
        GetPicture(IDR_CLASSIC_NOTIFICATION_WRENCH_P)));
  } else if (style_ == 66 && has_settings_) {
    const gfx::ImageSkia gear = gfx::CreateVectorIcon(
        kNotificationSettingsButtonOldIcon, 12, SkColorSetRGB(90, 90, 90));
    options_ = bar->AddChildView(std::make_unique<BarButton>(
        base::BindRepeating(&OpenSettings, notification.id()), settings_name,
        gear, gear, gear));
  }
  if (style_ == 25 || style_ == 47) {
    close_ = bar->AddChildView(std::make_unique<BarButton>(
        close, close_name, GetPicture(IDR_CLASSIC_NOTIFICATION_CLOSE),
        GetPicture(IDR_CLASSIC_NOTIFICATION_CLOSE_H),
        GetPicture(IDR_CLASSIC_NOTIFICATION_CLOSE_P)));
  } else if (style_ == 66) {
    const gfx::ImageSkia cross = gfx::CreateVectorIcon(
        kNotificationCloseButtonOldIcon, 12, SkColorSetRGB(90, 90, 90));
    close_ = bar->AddChildView(
        std::make_unique<BarButton>(close, close_name, cross, cross, cross));
  }
}

int ClassicNotificationView::PlaceParts(bool apply) const {
  return IsBalloon() ? PlaceBalloon(apply) : PlaceCard(apply);
}

int ClassicNotificationView::PlaceBalloon(bool apply) const {
  // notification_icon.html and notification_2line.html
  const bool is_5 = style_ == 5;
  const int margin = is_5 ? 4 : 8;
  const int left = icon_ ? (is_5 ? 60 : 46) : margin;
  const int text_width = kBalloonPageWidth - left - margin;

  int y = margin;
  if (title_) {
    // Lines of 16 pixel Arial are 20 high there with the space under them.
    const int height = title_->GetHeightForWidth(text_width) + (is_5 ? 2 : 0);
    if (apply) {
      title_->SetBounds(left, y, text_width, height);
    }
    y += height;
  }
  if (message_) {
    const int height = message_->GetHeightForWidth(text_width);
    if (apply) {
      message_->SetBounds(left, y, text_width, height);
    }
    y += height;
  }
  if (icon_) {
    const int size = is_5 ? 48 : 32;
    if (apply) {
      icon_->SetBounds(8, is_5 ? 6 : 8, size, size);
    }
    y = std::max(y, 8 + size);
  }
  y += margin;
  y = std::clamp(y, kBalloonPageMinHeight, is_5 ? 120 : 160);
  const gfx::Insets outside = GetOutside(style_);
  const int bar_height = GetBarHeight(style_);
  const int page_top = outside.top() + (is_5 ? 0 : bar_height);
  for (const auto& button : action_buttons_) {
    if (apply) {
      button->SetBounds(outside.left(), page_top + y, kBalloonPageWidth,
                        kCardButtonHeight);
    }
    y += kCardButtonHeight;
  }

  const int height = y + outside.height() + bar_height;
  if (!apply) {
    return height;
  }

  page_->SetBounds(outside.left(), page_top, kBalloonPageWidth, y);
  const int width = kBalloonPageWidth + outside.width();
  frame_->SetBounds(0, 0, width, height);
  if (is_5) {
    constexpr int kButtonWidth = 60;
    constexpr int kButtonHeight = 20;
    const int button_y = height - kButtonHeight - 4;
    close_->SetBounds(width - kButtonWidth - 1, button_y, kButtonWidth,
                      kButtonHeight);
    options_->SetBounds(width - 2 * kButtonWidth - 1, button_y, kButtonWidth,
                        kButtonHeight);
    source_->SetBounds(5, button_y, width - 2 * kButtonWidth - 7,
                       kButtonHeight);
  } else {
    close_->SetBounds(width - 24, outside.top() + 2, 18, 18);
    options_->SetBounds(width - 42, outside.top() + 3, 13, 13);
    source_->SetBounds(outside.left() + 6, outside.top(),
                       options_->x() - outside.left() - 10, bar_height);
  }
  return height;
}

int ClassicNotificationView::PlaceCard(bool apply) const {
  const int text_width = kCardWidth - kCardTextLeft - kCardTextRight;

  // How the old BoxLayout came out: every line has room, and the text is in the
  // middle of it.
  int y = 4;
  int title_lines = 0;
  if (title_) {
    const int font_height = title_->font_list().GetHeight();
    title_lines = std::max(
        1, title_->GetHeightForWidth(text_width) / std::max(1, font_height));
    y += 3;
    if (apply) {
      title_->SetBounds(kCardTextLeft,
                        y + (kCardTitleLineHeight - font_height) / 2,
                        text_width, title_lines * font_height);
    }
    y += title_lines * kCardTitleLineHeight;
  }
  if (message_) {
    const int font_height = message_->font_list().GetHeight();
    const int lines = std::max(
        1, message_->GetHeightForWidth(text_width) / std::max(1, font_height));
    y += 4;
    if (apply) {
      message_->SetBounds(kCardTextLeft,
                          y + (kCardMessageLineHeight - font_height) / 2,
                          text_width, lines * font_height);
    }
    y += lines * kCardMessageLineHeight;
  }
  if (progress_) {
    y += 16;
    if (apply) {
      progress_->SetBounds(kCardTextLeft, y, text_width, kProgressBarHeight);
    }
    y += kProgressBarHeight;
  }
  if (context_) {
    const int font_height = context_->font_list().GetHeight();
    y += 4;
    if (apply) {
      context_->SetBounds(kCardTextLeft,
                          y + (kCardMessageLineHeight - font_height) / 2,
                          text_width, font_height);
    }
    y += kCardMessageLineHeight;
  }
  y += 7;

  if (icon_background_ && apply) {
    icon_background_->SetBounds(0, 0, kCardIconSize, kCardIconSize);
  }
  if (icon_ && apply) {
    icon_->SetBounds(0, 0, kCardIconSize, kCardIconSize);
  }

  // There's more room under the icon if there's any.
  const int top_height = y;
  y = std::max(y, kCardIconSize);
  if (image_) {
    if (apply) {
      image_->SetBounds(0, y, kCardWidth, image_size_.height());
    }
    y += image_size_.height();
  }
  for (const auto& button : action_buttons_) {
    if (apply) {
      button->SetBounds(0, y, kCardWidth, kCardButtonHeight + 1);
    }
    y += kCardButtonHeight + 1;
  }
  if (y > kCardIconSize && y == top_height) {
    y = std::max(y, kCardIconSize + 16);
  }

  const gfx::Insets outside = GetOutside(style_);
  if (apply) {
    page_->SetBounds(outside.left(), outside.top(), kCardWidth, y);
    if (style_ == 47) {
      close_->SetBounds(kCardWidth - 23, 4, 18, 18);
    } else {
      close_->SetBounds(kCardWidth - 27, 1, 26, 26);
      if (options_) {
        options_->SetBounds(kCardWidth - 51, 1, 26, 26);
      }
    }
  }
  return y + outside.height();
}

void ClassicNotificationView::ShowMenu() {
  menu_model_ = std::make_unique<ui::SimpleMenuModel>(this);
  menu_model_->AddItem(kDisable,
                       GetText("Disable notifications from $1", source_text_));
  if (style_ != 5 && has_settings_) {
    menu_model_->AddItem(kSettings, GetText("Notification settings"));
  }
  menu_runner_ = std::make_unique<views::MenuRunner>(
      menu_model_.get(), views::MenuRunner::HAS_MNEMONICS);
  menu_runner_->RunMenuAt(
      GetWidget(), /*button_controller=*/nullptr, options_->GetBoundsInScreen(),
      views::MenuAnchorPosition::kTopRight, ui::mojom::MenuSourceType::kMouse);
}

BEGIN_METADATA(ClassicNotificationView)
END_METADATA

}  // namespace message_center
