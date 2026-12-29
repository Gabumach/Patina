// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/frame/classic_user_button.h"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/strings/string_util.h"
#include "build/build_config.h"
#include "cc/paint/paint_flags.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/avatar_menu.h"
#include "chrome/browser/profiles/avatar_menu_observer.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_attributes_entry.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/grit/branded_strings.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "components/prefs/pref_service.h"
#include "components/signin/public/base/signin_pref_names.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/base/theme_provider.h"
#include "ui/base/window_open_disposition.h"
#include "ui/base/window_open_disposition_utils.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/classic/look.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/geometry/skia_conversions.h"
#include "ui/gfx/image/canvas_image_source.h"
#include "ui/gfx/image/image_skia_operations.h"
#include "ui/gfx/shadow_value.h"
#include "ui/gfx/text_elider.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/bubble/bubble_border.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/focus_ring.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/painter.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/widget/widget.h"

#if BUILDFLAG(IS_WIN)
#include "base/win/windows_version.h"
#endif

namespace classic {

namespace {

// Chrome 47: new_avatar_button.cc and glass_browser_frame_view.cc.
constexpr int kSpaceAfterButton = 5;  // kNewAvatarButtonOffset
// Chrome 66: avatar_button.cc.
constexpr int kSpaceAfterRoundButton = 1;  // kProfileSwitcherButtonOffset
constexpr int kRoundButtonWidth = 46;      // kCondensibleButtonMinWidth
constexpr int kRoundPictureSize = 16;      // kGenericAvatarIconSize
constexpr int kButtonHeight = 20;     // SM_CYMENUSIZE + 1
constexpr int kMaxNameLength = 15;    // kMaxCharactersToDisplay

// Chrome 47: profile_chooser_view.cc.
constexpr int kMenuWidth = 250;  // kFixedMenuWidth
constexpr int kMenuMargin = 20;  // kButtonHEdgeMarginNew
constexpr int kBigPicture = 88;  // kLargeImageSide
constexpr int kSmallPicture = 32;
constexpr int kRowHeight = 40;
constexpr int kSpaceUnderSignIn = 22;
constexpr SkColor kMenuColor = SkColorSetRGB(0xFB, 0xFB, 0xFB);
constexpr SkColor kRowHoverColor = SkColorSetRGB(0xEB, 0xEB, 0xEB);
constexpr SkColor kLineColor = SkColorSetRGB(0xE9, 0xE9, 0xE9);
constexpr SkColor kTextColor = SkColorSetRGB(0x33, 0x33, 0x33);
// Where the menu is, from the button: under the tabs, and a bit to the right.
constexpr int kMenuBelow = 17;
constexpr int kMenuToTheRight = 19;

// A click on the button closes the menu, and shouldn't open it again.
constexpr base::TimeDelta kReopenTime = base::Milliseconds(200);

ProfileAttributesStorage* GetUsers() {
  ProfileManager* const manager = g_browser_process->profile_manager();
  return manager ? &manager->GetProfileAttributesStorage() : nullptr;
}

const gfx::ImageSkia& Picture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

class RoundPicture : public gfx::CanvasImageSource {
 public:
  RoundPicture(const gfx::ImageSkia& picture, int size)
      : CanvasImageSource(gfx::Size(size, size)),
        picture_(gfx::ImageSkiaOperations::CreateResizedImage(
            picture,
            skia::ImageOperations::RESIZE_BEST,
            gfx::Size(size, size))) {}

  void Draw(gfx::Canvas* canvas) override {
    const SkPath circle = SkPath::Oval(gfx::RectToSkRect(gfx::Rect(size())));
    canvas->ClipPath(circle, /*do_anti_alias=*/true);
    canvas->DrawImageInt(picture_, 0, 0);
  }

 private:
  const gfx::ImageSkia picture_;
};

// Who never chose a picture has the gray figure.
gfx::ImageSkia MakePicture(const AvatarMenu::Item& user, int size) {
  const ProfileAttributesEntry* const entry =
      GetUsers()->GetProfileAttributesWithPath(user.profile_path);
  const bool has_none =
      !entry || entry->IsUsingDefaultAvatar() || user.icon.IsEmpty();
  return gfx::CanvasImageSource::MakeImageSkia<RoundPicture>(
      has_none ? Picture(IDR_ERA47_USER_LARGE) : *user.icon.ToImageSkia(),
      size);
}

// Chrome 47's BlueButton.
class SignInButton : public views::LabelButton {
  METADATA_HEADER(SignInButton, views::LabelButton)

 public:
  SignInButton(PressedCallback callback, const std::u16string& text)
      : LabelButton(std::move(callback), text) {
    views::InkDrop::Get(this)->SetMode(views::InkDropHost::InkDropMode::OFF);
    SetHorizontalAlignment(gfx::ALIGN_CENTER);
    SetEnabledTextColors(SK_ColorWHITE);
    label()->SetAutoColorReadabilityEnabled(false);
    label()->SetFontList(
        label()->font_list().DeriveWithWeight(gfx::Font::Weight::MEDIUM));
    SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(6, 8)));
    SetFocusBehavior(FocusBehavior::ALWAYS);
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    const gfx::Rect bounds = GetLocalBounds();
    const bool pressed = GetState() == STATE_PRESSED;
    const SkColor fill = pressed ? SkColorSetRGB(0x42, 0x81, 0xF0)
                         : GetState() == STATE_HOVERED
                             ? SkColorSetRGB(0x67, 0xA1, 0xFF)
                             : SkColorSetRGB(0x5A, 0x97, 0xFF);
    canvas->FillRect(bounds, SkColorSetRGB(0x2B, 0x67, 0xCE));
    gfx::Rect inside = bounds;
    inside.Inset(1);
    canvas->FillRect(inside, pressed ? fill : SkColorSetRGB(0xAD, 0xCC, 0xFF));
    inside.Inset(1);
    canvas->FillRect(inside, fill);
  }
};

BEGIN_METADATA(SignInButton)
END_METADATA

// "Switch person" and so on. BackgroundColorHoverButton.
class MenuRow : public views::LabelButton {
  METADATA_HEADER(MenuRow, views::LabelButton)

 public:
  MenuRow(PressedCallback callback,
          const std::u16string& text,
          const gfx::ImageSkia& picture)
      : LabelButton(std::move(callback), text) {
    views::InkDrop::Get(this)->SetMode(views::InkDropHost::InkDropMode::OFF);
    views::FocusRing::Remove(this);
    SetImageModel(STATE_NORMAL, ui::ImageModel::FromImageSkia(picture));
    SetImageLabelSpacing(10);
    SetEnabledTextColors(kTextColor);
    SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(0, kMenuMargin)));
    SetMinSize(gfx::Size(kMenuWidth, kRowHeight));
    SetFocusBehavior(FocusBehavior::ALWAYS);
  }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    if (HasFocus() || GetState() == STATE_HOVERED ||
        GetState() == STATE_PRESSED) {
      canvas->FillRect(GetLocalBounds(), kRowHoverColor);
    }
  }
  void OnFocus() override {
    LabelButton::OnFocus();
    SchedulePaint();
  }
  void OnBlur() override {
    LabelButton::OnBlur();
    SchedulePaint();
  }
};

BEGIN_METADATA(MenuRow)
END_METADATA

// Chrome 47: ProfileChooserView.
class UserMenuView : public views::View, public AvatarMenuObserver {
  METADATA_HEADER(UserMenuView, views::View)

 public:
  UserMenuView(BrowserView* browser_view, bool with_other_users)
      : browser_view_(browser_view),
        with_other_users_(with_other_users),
        users_(GetUsers(), this, browser_view->browser()) {
    SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical));
    users_.RebuildMenu();
    MakeRows();
  }

  // AvatarMenuObserver:
  void OnAvatarMenuChanged(AvatarMenu* avatar_menu) override {
    MakeRows();
    InvalidateLayout();
    if (GetWidget()) {
      GetWidget()
          ->widget_delegate()
          ->AsBubbleDialogDelegate()
          ->SizeToContents();
    }
  }

 private:
  void MakeRows() {
    RemoveAllChildViews();
    std::vector<size_t> others;
    for (size_t i = 0; i < users_.GetNumberOfItems(); ++i) {
      if (users_.GetItemAt(i).active) {
        AddCard(i);
      } else {
        others.push_back(i);
      }
    }
    if (with_other_users_) {
      for (const size_t i : others) {
        AddRow(users_.GetItemAt(i).name,
               MakePicture(users_.GetItemAt(i), kSmallPicture),
               base::BindRepeating(&UserMenuView::SwitchTo,
                                   base::Unretained(this), i));
      }
    }
    AddRow(l10n_util::GetStringUTF16(IDS_CLASSIC_USER_SWITCH_PERSON),
           Picture(IDR_ERA47_USERS_BOX), Command(IDC_MANAGE_CHROME_PROFILES));
    AddRow(l10n_util::GetStringUTF16(IDS_CLASSIC_USER_GO_INCOGNITO),
           Picture(IDR_ERA47_USER_INCOGNITO),
           Command(IDC_NEW_INCOGNITO_WINDOW));
  }

  // The user of this window.
  void AddCard(size_t index) {
    const AvatarMenu::Item& user = users_.GetItemAt(index);
    // `user.username` says "Not signed in" if there's none.
    const ProfileAttributesEntry* const entry =
        GetUsers()->GetProfileAttributesWithPath(user.profile_path);
    const std::u16string address =
        entry ? entry->GetUserName() : std::u16string();
    auto* const card = AddChildView(std::make_unique<views::View>());
    auto* const layout =
        card->SetLayoutManager(std::make_unique<views::BoxLayout>(
            views::BoxLayout::Orientation::kVertical,
            gfx::Insets::TLBR(kMenuMargin, kMenuMargin, kSpaceUnderSignIn,
                              kMenuMargin),
            /*between_child_spacing=*/8));
    layout->set_minimum_cross_axis_size(kMenuWidth);

    auto* const picture = card->AddChildView(
        std::make_unique<views::ImageButton>(base::BindRepeating(
            &UserMenuView::Edit, base::Unretained(this), index)));
    picture->SetImageModel(
        views::Button::STATE_NORMAL,
        ui::ImageModel::FromImageSkia(MakePicture(user, kBigPicture)));
    picture->SetImageHorizontalAlignment(views::ImageButton::ALIGN_CENTER);
    picture->SetTooltipText(user.name);
    picture->GetViewAccessibility().SetName(
        l10n_util::GetStringUTF16(IDS_CLASSIC_AVATAR_EDIT));

    auto* const name =
        AddText(card, users_.GetNumberOfItems() == 1 && address.empty()
                          ? l10n_util::GetStringUTF16(IDS_CLASSIC_USER_YOU)
                          : user.name);
    name->SetFontList(name->font_list().DeriveWithSizeDelta(3));

    if (!address.empty()) {
      auto* const label = AddText(card, address);
      label->SetElideBehavior(gfx::ELIDE_EMAIL);
      label->SetEnabledColor(SkColorSetRGB(0x96, 0x96, 0x96));
      return;
    }
    if (!browser_view_->GetProfile()->GetPrefs()->GetBoolean(
            ::prefs::kSigninAllowed)) {
      return;
    }
    auto* const why = AddText(
        card, l10n_util::GetStringUTF16(IDS_CLASSIC_USER_SIGN_IN_PROMO));
    why->SetMultiLine(true);
    why->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    why->SizeToFit(kMenuWidth - 2 * kMenuMargin);
    auto* const sign_in = card->AddChildView(std::make_unique<SignInButton>(
        Command(IDC_TURN_ON_SYNC),
        l10n_util::GetStringFUTF16(
            IDS_CLASSIC_USER_SIGN_IN,
            l10n_util::GetStringUTF16(IDS_SHORT_PRODUCT_NAME))));
    sign_in->SetProperty(views::kMarginsKey, gfx::Insets::VH(0, 2));
  }

  views::Label* AddText(views::View* parent, const std::u16string& text) {
    auto* const label =
        parent->AddChildView(std::make_unique<views::Label>(text));
    label->SetAutoColorReadabilityEnabled(false);
    label->SetEnabledColor(kTextColor);
    label->SetBackgroundColor(kMenuColor);
    return label;
  }

  void AddRow(const std::u16string& text,
              const gfx::ImageSkia& picture,
              views::Button::PressedCallback callback) {
    auto* const line = AddChildView(std::make_unique<views::View>());
    line->SetPreferredSize(gfx::Size(kMenuWidth, 1));
    line->SetBackground(views::CreateSolidBackground(kLineColor));
    AddChildView(std::make_unique<MenuRow>(std::move(callback), text, picture));
  }

  views::Button::PressedCallback Command(int command) {
    return base::BindRepeating(&UserMenuView::Execute, base::Unretained(this),
                               command);
  }

  void Execute(int command) {
    BrowserWindowInterface* const browser = browser_view_->browser();
    GetWidget()->Close();
    chrome::ExecuteCommand(browser, command);
  }

  void SwitchTo(size_t index, const ui::Event& event) {
    users_.SwitchToProfile(index,
                           ui::DispositionFromEventFlags(event.flags()) ==
                               WindowOpenDisposition::NEW_WINDOW);
    GetWidget()->Close();
  }

  void Edit(size_t index) {
    users_.EditProfile(index);
    GetWidget()->Close();
  }

  const raw_ptr<BrowserView> browser_view_;
  const bool with_other_users_;
  AvatarMenu users_;
};

BEGIN_METADATA(UserMenuView)
END_METADATA

}  // namespace

UserButton::UserButton(BrowserView* browser_view)
    : LabelButton(
          base::BindRepeating(&UserButton::OnPressed, base::Unretained(this))),
      browser_view_(browser_view) {
  SetProperty(views::kViewIgnoredByLayoutKey, true);
  SetTriggerableEventFlags(ui::EF_LEFT_MOUSE_BUTTON |
                           ui::EF_RIGHT_MOUSE_BUTTON);
  SetFocusBehavior(FocusBehavior::ACCESSIBLE_ONLY);
  SetAnimateOnStateChange(false);
  views::InkDrop::Get(this)->SetMode(views::InkDropHost::InkDropMode::OFF);
  views::FocusRing::Remove(this);
  SetHorizontalAlignment(gfx::ALIGN_CENTER);
  SetEnabledTextColors(SK_ColorWHITE);
  label()->SetAutoColorReadabilityEnabled(false);
  label()->SetSubpixelRenderingEnabled(false);
  label()->SetFontList(label()->font_list().DeriveWithHeightUpperBound(16));
  SetBorder(views::CreateEmptyBorder(gfx::Insets::TLBR(2, 8, 4, 8)));
  SetVisible(false);
  if (ProfileAttributesStorage* const users = GetUsers()) {
    users_observation_.Observe(users);
  }
}

UserButton::~UserButton() = default;

BrowserView* UserButton::browser_view() const {
  return static_cast<BrowserView*>(
      const_cast<views::View*>(browser_view_.view()));
}

bool UserButton::ShouldShow() const {
  return browser_view() && Numbers().has_user_button &&
         GetAvatarChoice() != AvatarChoice::kNever &&
         browser_view()->GetIsNormalType() &&
         browser_view()->GetTabStripVisible() &&
         browser_view()->GetProfile()->IsRegularProfile();
}

int UserButton::GetSpace() const {
  return ShouldShow() ? GetPreferredSize({}).width() + GetSpaceAfter() : 0;
}

void UserButton::UpdatePlace(const gfx::Rect& caption_buttons,
                             bool buttons_on_the_left) {
  const bool visible = ShouldShow();
  SetVisible(visible);
  if (!visible) {
    return;
  }
  const int width = GetPreferredSize({}).width();
  SetBounds(buttons_on_the_left ? caption_buttons.right() + GetSpaceAfter()
                                : caption_buttons.x() - GetSpaceAfter() - width,
            caption_buttons.y() - (IsRound() ? 1 : 0), width, kButtonHeight);
}

UserButton::Style UserButton::GetStyle() const {
  if (!GetWidget() || !GetWidget()->ShouldUseNativeFrame() ||
      (GetThemeProvider() &&
       GetThemeProvider()->HasCustomImage(IDR_THEME_FRAME))) {
    return Style::kThemed;
  }
#if BUILDFLAG(IS_WIN)
  if (base::win::GetVersion() < base::win::Version::WIN8) {
    return Style::kGlass;
  }
#endif
  return Style::kFlat;
}

bool UserButton::IsRound() const {
  if (!Numbers().user_button_is_round || !GetWidget() ||
      !GetWidget()->ShouldUseNativeFrame()) {
    return false;
  }
#if BUILDFLAG(IS_WIN)
  // On older ones, Chrome 66's button was still the one of Chrome 47.
  return base::win::GetVersion() >= base::win::Version::WIN10;
#else
  return true;
#endif
}

SkColor UserButton::GetRoundColor() const {
  return GetColorProvider() && color_utils::IsDark(GetColorProvider()->GetColor(
                                   ui::kColorFrameActive))
             ? SK_ColorWHITE
             : SK_ColorBLACK;
}

int UserButton::GetSpaceAfter() const {
  return IsRound() ? kSpaceAfterRoundButton : kSpaceAfterButton;
}

void UserButton::PaintButtonContents(gfx::Canvas* canvas) {
  if (IsRound()) {
    const bool pressed = menu_.view() || GetState() == STATE_PRESSED;
    if (pressed || GetState() == STATE_HOVERED) {
      canvas->FillRect(GetLocalBounds(),
                       SkColorSetA(GetRoundColor(), pressed ? 0x33 : 0x1A));
    }
    return;
  }
  static constexpr int kPictures[3][3] = {
      {IDR_ERA47_USER_BUTTON_THEMED, IDR_ERA47_USER_BUTTON_THEMED_H,
       IDR_ERA47_USER_BUTTON_THEMED_P},
      {IDR_ERA47_USER_BUTTON_GLASS, IDR_ERA47_USER_BUTTON_GLASS_H,
       IDR_ERA47_USER_BUTTON_GLASS_P},
      {IDR_ERA47_USER_BUTTON_FLAT, IDR_ERA47_USER_BUTTON_FLAT_H,
       IDR_ERA47_USER_BUTTON_FLAT_P}};
  const int state = menu_.view() || GetState() == STATE_PRESSED ? 2
                    : GetState() == STATE_HOVERED               ? 1
                                                                : 0;
  const gfx::ImageSkia& picture =
      Picture(kPictures[static_cast<size_t>(GetStyle())][state]);
  // One row in the middle of it is stretched, and 6 px.
  constexpr int kTop = 13;
  constexpr int kSides = 6;
  views::Painter::CreateImagePainter(
      picture,
      gfx::Insets::TLBR(kTop, kSides, picture.height() - kTop - 1, kSides))
      ->Paint(canvas, size());
}

gfx::Rect UserButton::GetAnchorBoundsInScreen() const {
  gfx::Rect bounds = LabelButton::GetAnchorBoundsInScreen();
  bounds.set_width(bounds.width() + kMenuToTheRight);
  bounds.set_height(bounds.height() + kMenuBelow);
  return bounds;
}

void UserButton::AddedToWidget() {
  LabelButton::AddedToWidget();
  Update();
}

void UserButton::OnThemeChanged() {
  LabelButton::OnThemeChanged();
  Update();
}

void UserButton::Update() {
  const ProfileAttributesStorage* const users = GetUsers();
  if (!users || !browser_view()) {
    return;
  }
  const std::vector<ProfileAttributesEntry*> all =
      const_cast<ProfileAttributesStorage*>(users)->GetAllProfilesAttributes();
  const size_t count = std::ranges::count_if(
      all,
      [](const ProfileAttributesEntry* user) { return !user->IsOmitted(); });
  const auto me = std::ranges::find(
      all, browser_view()->GetProfile()->GetPath(),
      [](const ProfileAttributesEntry* user) { return user->GetPath(); });
  if (me == all.end()) {
    return;
  }
  const std::u16string name = (*me)->GetName();
  // The figure is for people who have nothing to do with users.
  const bool figure = count <= 1 && (*me)->GetUserName().empty();
  SetText(
      figure ? std::u16string()
             : gfx::TruncateString(name, kMaxNameLength, gfx::CHARACTER_BREAK));
  const bool round = IsRound();
  SetEnabledTextColors(round ? GetRoundColor() : SK_ColorWHITE);
  label()->SetShadows(
      figure || round
          ? gfx::ShadowValues()
          : gfx::ShadowValues(
                10, gfx::ShadowValue(gfx::Vector2d(), 1.0f, SK_ColorDKGRAY)));
  static constexpr int kFigures[] = {IDR_ERA47_USER_FIGURE_THEMED,
                                     IDR_ERA47_USER_FIGURE_GLASS,
                                     IDR_ERA47_USER_FIGURE_FLAT};
  SetImageModel(
      STATE_NORMAL,
      figure && round
          ? std::make_optional(ui::ImageModel::FromVectorIcon(
                kClassicAccountCircleIcon, SkColorSetA(GetRoundColor(), 0x89),
                kRoundPictureSize))
      : figure ? std::make_optional(ui::ImageModel::FromImageSkia(
                     Picture(kFigures[static_cast<size_t>(GetStyle())])))
               : std::nullopt);
  SetImageLabelSpacing(0);
  // It gets narrower too.
  SetMinSize(gfx::Size(round ? kRoundButtonWidth : 0, 0));
  GetViewAccessibility().SetName(
      name.empty() ? l10n_util::GetStringUTF16(IDS_CLASSIC_AVATAR_MENU_NAME)
                   : name);
  SetTooltipText(name);
  PreferredSizeChanged();
  if (parent()) {
    parent()->InvalidateLayout();
  }
  browser_view()->InvalidateLayout();
  SchedulePaint();
}

void UserButton::OnPressed(const ui::Event& event) {
  ShowMenu(event.IsMouseEvent() &&
           event.AsMouseEvent()->IsOnlyRightMouseButton());
}

void UserButton::ShowMenu(bool with_other_users) {
  if (menu_.view()) {
    menu_.view()->GetWidget()->Close();
    return;
  }
  if (!browser_view() ||
      base::TimeTicks::Now() - menu_closed_time_ < kReopenTime) {
    return;
  }
  auto bubble = std::make_unique<views::BubbleDialogDelegate>(
      this, views::BubbleBorder::TOP_RIGHT);
  bubble->SetButtons(static_cast<int>(ui::mojom::DialogButton::kNone));
  bubble->SetShowTitle(false);
  bubble->SetShowCloseButton(false);
  bubble->set_margins(gfx::Insets());
  bubble->set_fixed_width(kMenuWidth);
  bubble->SetBackgroundColor(kMenuColor);
  bubble->SetAccessibleTitle(
      l10n_util::GetStringUTF16(IDS_CLASSIC_AVATAR_MENU_NAME));
  bubble->RegisterWindowClosingCallback(
      base::BindOnce(&UserButton::OnMenuClosed, weak_factory_.GetWeakPtr()));
  menu_.SetView(bubble->SetContentsView(
      std::make_unique<UserMenuView>(browser_view(), with_other_users)));
  views::BubbleDialogDelegate::CreateBubbleDeprecated(
      std::move(bubble), views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET)
      ->Show();
  SchedulePaint();
}

void UserButton::OnMenuClosed() {
  menu_.SetView(nullptr);
  menu_closed_time_ = base::TimeTicks::Now();
  SchedulePaint();
}

void UserButton::OnProfileAdded(const base::FilePath& profile_path) {
  Update();
}

void UserButton::OnProfileWasRemoved(const base::FilePath& profile_path,
                                     const std::u16string& profile_name) {
  Update();
}

void UserButton::OnProfileNameChanged(const base::FilePath& profile_path,
                                      const std::u16string& old_profile_name) {
  Update();
}

void UserButton::OnProfileAuthInfoChanged(const base::FilePath& profile_path) {
  Update();
}

void UserButton::OnProfileIsOmittedChanged(const base::FilePath& profile_path) {
  Update();
}

BEGIN_METADATA(UserButton)
END_METADATA

}  // namespace classic
