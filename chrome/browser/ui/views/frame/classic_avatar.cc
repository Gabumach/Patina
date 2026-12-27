// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/frame/classic_avatar.h"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/avatar_menu.h"
#include "chrome/browser/profiles/avatar_menu_observer.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_attributes_entry.h"
#include "chrome/browser/profiles/profile_avatar_icon_util.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "chrome/browser/profiles/profile_window.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/themed_background.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/base/window_open_disposition.h"
#include "ui/base/window_open_disposition_utils.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/classic/look.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/image/canvas_image_source.h"
#include "ui/gfx/image/image.h"
#include "ui/gfx/image/image_skia_operations.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/bubble/bubble_border.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/controls/button/button_controller.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/link.h"
#include "ui/views/controls/separator.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/widget/widget.h"

namespace classic {

namespace {

// Chrome 25: profile_info_util.h.
constexpr int kAvatarWidth = 38;
constexpr int kAvatarHeight = 31;
constexpr int kPhotoSize = kAvatarHeight - 2;
constexpr SkColor kPhotoShadow = SkColorSetARGB(83, 0, 0, 0);
constexpr SkColor kPhotoHighlight = SkColorSetARGB(128, 255, 255, 255);

// Chrome 25: avatar_menu_bubble_view.cc.
constexpr int kItemHeight = 44;
constexpr int kItemMarginY = 4;
constexpr int kIconMarginX = 6;
constexpr int kSeparatorPaddingY = 5;
constexpr int kMaxItemTextWidth = 200;
constexpr int kNameStatePaddingY = 2;
constexpr int kMenuMaxWidth = 800;
constexpr int kMenuMinWidth = 175;
constexpr SkColor kMenuColor = SK_ColorWHITE;
constexpr SkColor kHighlightColor = SkColorSetRGB(0xE3, 0xED, 0xF6);
// Chrome 25: bubble_delegate.cc.
constexpr int kMenuMargin = 6;

// A click on the picture closes the menu, and shouldn't open it again.
constexpr base::TimeDelta kReopenTime = base::Milliseconds(200);

ProfileAttributesStorage* GetUsers() {
  ProfileManager* const manager = g_browser_process->profile_manager();
  return manager ? &manager->GetProfileAttributesStorage() : nullptr;
}

// Which of the 26 old pictures a user has who never chose one. Today that's a
// round figure in the colors of the theme. Chrome 25 gave the first user the
// first picture, the next one the second and so on. The folder's name keeps it
// the same: "Default", "Profile 1".
size_t GetDefaultPictureIndex(const base::FilePath& profile_path) {
  const std::string name = profile_path.BaseName().MaybeAsASCII();
  const size_t digits = name.find_first_of("0123456789");
  int number = 0;
  if (digits != std::string::npos) {
    base::StringToInt(name.substr(digits), &number);
  }
  return static_cast<size_t>(std::max(number, 0)) %
         profiles::GetPlaceholderAvatarIndex();
}

// The user's picture as it is. `is_photo` if it's not one of the old ones.
gfx::ImageSkia GetPicture(const ProfileAttributesEntry& user, bool& is_photo) {
  is_photo = user.IsUsingGAIAPicture() && user.GetGAIAPicture();
  if (is_photo) {
    return user.GetGAIAPicture()->AsImageSkia();
  }
  size_t index = user.GetAvatarIconIndex();
  if (profiles::IsModernAvatarIconIndex(index)) {
    is_photo = true;
    return user.GetAvatarIcon(kPhotoSize).AsImageSkia();
  }
  if (index == profiles::GetPlaceholderAvatarIndex()) {
    index = GetDefaultPictureIndex(user.GetPath());
  }
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(
      profiles::GetDefaultAvatarIconResourceIDAtIndex(index));
}

// Chrome 25's GetAvatarIconForMenu(): a photo with a thin border.
class PhotoForMenu : public gfx::CanvasImageSource {
 public:
  explicit PhotoForMenu(const gfx::ImageSkia& photo)
      : CanvasImageSource(gfx::Size(kAvatarWidth, kAvatarHeight)),
        photo_(gfx::ImageSkiaOperations::CreateResizedImage(
            photo,
            skia::ImageOperations::RESIZE_BEST,
            gfx::Size(kPhotoSize, kPhotoSize))) {}

  void Draw(gfx::Canvas* canvas) override {
    gfx::Rect bounds(size());
    bounds.ClampToCenteredSize(gfx::Size(kPhotoSize, kPhotoSize));
    canvas->DrawImageInt(photo_, bounds.x(), bounds.y());
    canvas->FillRect(gfx::Rect(bounds.x(), bounds.y(), bounds.width(), 1),
                     kPhotoShadow);
    canvas->FillRect(
        gfx::Rect(bounds.x(), bounds.bottom() - 1, bounds.width(), 1),
        kPhotoShadow);
    canvas->FillRect(
        gfx::Rect(bounds.x(), bounds.y() + 1, 1, bounds.height() - 2),
        kPhotoShadow);
    canvas->FillRect(
        gfx::Rect(bounds.right() - 1, bounds.y() + 1, 1, bounds.height() - 2),
        kPhotoShadow);
  }

 private:
  const gfx::ImageSkia photo_;
};

// The picture of the user whose window this is, with a check mark.
class PictureWithCheckMark : public gfx::CanvasImageSource {
 public:
  PictureWithCheckMark(const gfx::ImageSkia& picture,
                       const gfx::ImageSkia& mark)
      : CanvasImageSource(gfx::Size(picture.width() + mark.width() / 5,
                                    picture.height() + mark.height() / 3)),
        picture_(picture),
        mark_(mark) {}

  void Draw(gfx::Canvas* canvas) override {
    canvas->DrawImageInt(picture_, 0, 0);
    canvas->DrawImageInt(mark_, size().width() - mark_.width(),
                         size().height() - mark_.height());
  }

 private:
  const gfx::ImageSkia picture_;
  const gfx::ImageSkia mark_;
};

std::unique_ptr<views::Label> CreateLabel(const std::u16string& text,
                                          int size_delta,
                                          bool bold) {
  auto label = std::make_unique<views::Label>(text);
  label->SetFontList(label->font_list().Derive(
      size_delta, gfx::Font::NORMAL,
      bold ? gfx::Font::Weight::BOLD : gfx::Font::Weight::NORMAL));
  label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  label->SetCanProcessEventsWithinSubtree(false);
  return label;
}

// One user in the menu.
class UserRow : public views::Button {
  METADATA_HEADER(UserRow, views::Button)

 public:
  UserRow(const AvatarMenu::Item& user,
          gfx::ImageSkia picture,
          PressedCallback switch_to,
          base::RepeatingClosure edit)
      : Button(std::move(switch_to)) {
    SetFocusBehavior(FocusBehavior::ALWAYS);
    // The link inside keeps the whole row blue.
    SetNotifyEnterExitOnChild(true);
    GetViewAccessibility().SetName(
        l10n_util::GetStringFUTF16(IDS_CLASSIC_AVATAR_SWITCH_USER, user.name));

    if (user.active) {
      picture = gfx::CanvasImageSource::MakeImageSkia<PictureWithCheckMark>(
          picture, *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(
                       IDR_ERA25_PROFILE_SELECTED));
    }
    picture_ = AddChildView(std::make_unique<views::ImageView>(
        ui::ImageModel::FromImageSkia(picture)));
    picture_->SetCanProcessEventsWithinSubtree(false);
    has_check_mark_ = user.active;

    name_ = AddChildView(CreateLabel(user.name, 1, user.active));
    state_ = AddChildView(CreateLabel(
        user.username.empty()
            ? l10n_util::GetStringUTF16(IDS_PROFILES_LOCAL_PROFILE_STATE)
            : user.username,
        -1, false));
    state_->SetEnabled(false);
    if (!user.username.empty()) {
      state_->SetElideBehavior(gfx::ELIDE_EMAIL);
    }

    if (user.active && edit) {
      edit_ = AddChildView(std::make_unique<views::Link>(
          l10n_util::GetStringUTF16(IDS_CLASSIC_AVATAR_EDIT)));
      edit_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
      edit_->SetCallback(std::move(edit));
      // Its focus counts for the row.
      edit_watcher_ = std::make_unique<ViewWatcher>(
          edit_, base::BindRepeating(&UserRow::UpdateHighlight,
                                     base::Unretained(this)));
    }
    UpdateHighlight();
  }

  // views::Button:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    int text_width = std::max(name_->GetPreferredSize({}).width(),
                              state_->GetPreferredSize({}).width());
    if (edit_) {
      text_width = std::max(text_width, edit_->GetPreferredSize({}).width());
    }
    return gfx::Size(
        kAvatarWidth + kIconMarginX + std::min(kMaxItemTextWidth, text_width),
        kItemHeight);
  }

  void Layout(PassKey) override {
    const gfx::Size picture = picture_->GetPreferredSize({});
    // With the check mark it's wider, and that goes into the margin.
    picture_->SetBounds(
        has_check_mark_ ? 0 : (kAvatarWidth - picture.width()) / 2,
        (height() - picture.height()) / 2, picture.width(), picture.height());

    const int x = kAvatarWidth + kIconMarginX;
    const int width = std::max(this->width() - x, 0);
    const gfx::Size name = name_->GetPreferredSize({});
    const gfx::Size state = state_->GetPreferredSize({});
    const gfx::Size edit = edit_ ? edit_->GetPreferredSize({}) : gfx::Size();
    const int height = name.height() + kNameStatePaddingY +
                       std::max(state.height(), edit.height());
    const int y = (this->height() - height) / 2;
    name_->SetBounds(x, y, std::min(name.width(), width), name.height());
    // In the same place, there's only one of them at a time.
    state_->SetBounds(x, y + height - state.height(),
                      std::min(state.width(), width), state.height());
    if (edit_) {
      edit_->SetBounds(x, y + height - edit.height(),
                       std::min(edit.width(), width), edit.height());
    }
  }

  void OnMouseEntered(const ui::MouseEvent& event) override {
    Button::OnMouseEntered(event);
    is_mouse_inside_ = true;
    UpdateHighlight();
  }
  void OnMouseExited(const ui::MouseEvent& event) override {
    Button::OnMouseExited(event);
    is_mouse_inside_ = false;
    UpdateHighlight();
  }
  void OnFocus() override {
    Button::OnFocus();
    UpdateHighlight();
  }
  void OnBlur() override {
    Button::OnBlur();
    UpdateHighlight();
  }

 private:
  void UpdateHighlight() {
    const bool highlight =
        is_mouse_inside_ || HasFocus() || (edit_ && edit_->HasFocus());
    const SkColor color = highlight ? kHighlightColor : kMenuColor;
    SetBackground(views::CreateSolidBackground(color));
    name_->SetBackgroundColor(color);
    state_->SetBackgroundColor(color);
    if (edit_) {
      edit_->SetBackgroundColor(color);
      // Stays in the tab order: hiding it would take its focus away.
      edit_->SetVisible(highlight);
      state_->SetVisible(!highlight);
    }
    SchedulePaint();
  }

  raw_ptr<views::ImageView> picture_;
  raw_ptr<views::Label> name_;
  raw_ptr<views::Label> state_;
  raw_ptr<views::Link> edit_ = nullptr;
  bool has_check_mark_ = false;
  bool is_mouse_inside_ = false;
  std::unique_ptr<ViewWatcher> edit_watcher_;
};

BEGIN_METADATA(UserRow)
END_METADATA

// Chrome 25: AvatarMenuViewView.
class AvatarMenuView : public views::View, public AvatarMenuObserver {
  METADATA_HEADER(AvatarMenuView, views::View)

 public:
  explicit AvatarMenuView(BrowserView* browser_view)
      : users_(GetUsers(), this, browser_view->browser()) {
    AddAccelerator(ui::Accelerator(ui::VKEY_DOWN, ui::EF_NONE));
    AddAccelerator(ui::Accelerator(ui::VKEY_UP, ui::EF_NONE));
    users_.RebuildMenu();
    MakeRows();
  }

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    int width = kMenuMinWidth;
    int height = 0;
    for (const views::View* row : rows_) {
      const gfx::Size size = row->GetPreferredSize({});
      width = std::max(width, size.width());
      height += size.height() + kItemMarginY;
    }
    if (new_user_) {
      const gfx::Size size = new_user_->GetPreferredSize({});
      width = std::max(width, size.width() + kAvatarWidth + kIconMarginX);
      height += 2 * kSeparatorPaddingY +
                separator_->GetPreferredSize({}).height() + size.height();
    }
    return gfx::Size(std::min(width, kMenuMaxWidth), height);
  }

  void Layout(PassKey) override {
    int y = 0;
    for (views::View* row : rows_) {
      const int height = row->GetPreferredSize({}).height();
      row->SetBounds(0, y, width(), height);
      y += height + kItemMarginY;
    }
    if (new_user_) {
      y += kSeparatorPaddingY;
      const int separator = separator_->GetPreferredSize({}).height();
      separator_->SetBounds(0, y, width(), separator);
      y += separator + kSeparatorPaddingY;
      const gfx::Size size = new_user_->GetPreferredSize({});
      new_user_->SetBounds(kAvatarWidth + kIconMarginX, y, size.width(),
                           size.height());
    }
  }

  // Up and down go through the users.
  bool AcceleratorPressed(const ui::Accelerator& accelerator) override {
    const bool down = accelerator.key_code() == ui::VKEY_DOWN;
    if (!down && accelerator.key_code() != ui::VKEY_UP) {
      return View::AcceleratorPressed(accelerator);
    }
    if (rows_.empty()) {
      return true;
    }
    const auto focused = std::ranges::find_if(
        rows_, [](const views::View* row) { return row->HasFocus(); });
    const size_t count = rows_.size();
    size_t index = 0;
    if (focused == rows_.end()) {
      index = down ? 0 : count - 1;
    } else {
      index = (focused - rows_.begin() + (down ? 1 : count - 1)) % count;
    }
    rows_[index]->RequestFocus();
    return true;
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
    rows_.clear();
    separator_ = nullptr;
    new_user_ = nullptr;
    RemoveAllChildViews();

    for (size_t i = 0; i < users_.GetNumberOfItems(); ++i) {
      const AvatarMenu::Item& item = users_.GetItemAt(i);
      ProfileAttributesEntry* const user =
          GetUsers()->GetProfileAttributesWithPath(item.profile_path);
      if (!user) {
        continue;
      }
      bool is_photo = false;
      gfx::ImageSkia picture = GetPicture(*user, is_photo);
      if (is_photo) {
        picture = gfx::CanvasImageSource::MakeImageSkia<PhotoForMenu>(picture);
      }
      base::RepeatingClosure edit;
      if (item.active && users_.ShouldShowEditProfileLink()) {
        edit = base::BindRepeating(&AvatarMenuView::Edit,
                                   base::Unretained(this), i);
      }
      rows_.push_back(AddChildView(std::make_unique<UserRow>(
          item, picture,
          base::BindRepeating(&AvatarMenuView::SwitchTo, base::Unretained(this),
                              i),
          std::move(edit))));
    }

    if (users_.ShouldShowAddNewProfileLink()) {
      separator_ = AddChildView(std::make_unique<views::Separator>());
      new_user_ = AddChildView(std::make_unique<views::Link>(
          l10n_util::GetStringUTF16(IDS_CLASSIC_AVATAR_NEW_USER)));
      new_user_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
      new_user_->SetCallback(base::BindRepeating(&AvatarMenuView::AddUser,
                                                 base::Unretained(this)));
    }
  }

  void SwitchTo(size_t index, const ui::Event& event) {
    // A click on the user of this window does nothing.
    if (users_.GetItemAt(index).active) {
      return;
    }
    users_.SwitchToProfile(index,
                           ui::DispositionFromEventFlags(event.flags()) ==
                               WindowOpenDisposition::NEW_WINDOW);
    GetWidget()->Close();
  }

  void Edit(size_t index) {
    users_.EditProfile(index);
    GetWidget()->Close();
  }

  // Makes one right away and opens its window, like Chrome 25. Today there's a
  // window with questions first.
  void AddUser() {
    ProfileManager::CreateMultiProfileAsync(
        GetUsers()->ChooseNameForNewProfile(),
        profiles::GetPlaceholderAvatarIndex(), /*is_hidden=*/false,
        base::BindOnce([](Profile* profile) {
          if (profile) {
            profiles::SwitchToProfile(profile->GetPath(),
                                      /*always_create=*/true);
          }
        }));
    GetWidget()->Close();
  }

  AvatarMenu users_;
  std::vector<raw_ptr<views::View>> rows_;
  raw_ptr<views::Separator> separator_ = nullptr;
  raw_ptr<views::Link> new_user_ = nullptr;
};

BEGIN_METADATA(AvatarMenuView)
END_METADATA

}  // namespace

bool ShouldShowAvatar(const BrowserView* browser_view) {
  if (!browser_view || !browser_view->GetIsNormalType() ||
      !browser_view->GetTabStripVisible() ||
      !browser_view->GetProfile()->IsRegularProfile()) {
    return false;
  }
  switch (GetAvatarChoice()) {
    case AvatarChoice::kAlways:
      return true;
    case AvatarChoice::kNever:
      return false;
    case AvatarChoice::kAsInEra:
      break;
  }
  const ProfileAttributesStorage* const users = GetUsers();
  return Numbers().has_user_picture && users &&
         std::ranges::count_if(users->GetAllProfilesAttributes(),
                               [](const ProfileAttributesEntry* user) {
                                 return !user->IsOmitted();
                               }) > 1;
}

ViewWatcher::ViewWatcher(views::View* view, base::RepeatingClosure changed)
    : changed_(std::move(changed)) {
  observation_.Observe(view);
}

ViewWatcher::~ViewWatcher() = default;

bool ViewWatcher::IsWatching(const views::View* view) const {
  return observation_.GetSource() == view;
}

void ViewWatcher::OnViewBoundsChanged(views::View* observed_view) {
  changed_.Run();
}

void ViewWatcher::OnViewVisibilityChanged(views::View* observed_view,
                                          views::View* starting_view,
                                          bool visible) {
  changed_.Run();
}

void ViewWatcher::OnViewFocused(views::View* observed_view) {
  changed_.Run();
}

void ViewWatcher::OnViewBlurred(views::View* observed_view) {
  changed_.Run();
}

void ViewWatcher::OnViewIsDeleting(views::View* observed_view) {
  observation_.Reset();
}

AvatarButton::AvatarButton(BrowserView* browser_view)
    : Button(
          base::BindRepeating(&AvatarButton::ShowMenu, base::Unretained(this))),
      browser_view_(browser_view) {
  SetProperty(views::kViewIgnoredByLayoutKey, true);
  SetFocusBehavior(FocusBehavior::ACCESSIBLE_ONLY);
  // The figures look the other way.
  SetFlipCanvasOnPaintForRTLUI(true);
  // It's a menu.
  button_controller()->set_notify_action(
      views::ButtonController::NotifyAction::kOnPress);
  GetViewAccessibility().SetName(
      l10n_util::GetStringUTF16(IDS_CLASSIC_AVATAR_MENU_NAME));
  SetVisible(false);
  if (ProfileAttributesStorage* const users = GetUsers()) {
    users_observation_.Observe(users);
  }
  UpdatePicture();
}

AvatarButton::~AvatarButton() = default;

BrowserView* AvatarButton::browser_view() {
  return static_cast<BrowserView*>(browser_view_.view());
}

void AvatarButton::UpdatePlace() {
  views::View* const tabs =
      browser_view() ? browser_view()->tab_strip_view() : nullptr;
  if (!tabs) {
    SetVisible(false);
    return;
  }
  if (!tabs_watcher_ || !tabs_watcher_->IsWatching(tabs)) {
    tabs_watcher_ = std::make_unique<ViewWatcher>(
        tabs, base::BindRepeating(&AvatarButton::UpdatePlace,
                                  base::Unretained(this)));
  }
  const bool visible = ShouldShowAvatar(browser_view());
  SetVisible(visible);
  if (visible) {
    SetBoundsRect(
        ThemedBackground::GetClassicAvatarBounds(parent(), browser_view()));
  }
}

void AvatarButton::ShowMenu() {
  if (menu_.view()) {
    menu_.view()->GetWidget()->Close();
    return;
  }
  if (!browser_view() ||
      base::TimeTicks::Now() - menu_closed_time_ < kReopenTime) {
    return;
  }
  auto bubble = std::make_unique<views::BubbleDialogDelegate>(
      this, views::BubbleBorder::TOP_LEFT);
  bubble->SetButtons(static_cast<int>(ui::mojom::DialogButton::kNone));
  bubble->SetShowTitle(false);
  bubble->SetShowCloseButton(false);
  bubble->set_margins(gfx::Insets(kMenuMargin));
  bubble->SetBackgroundColor(kMenuColor);
  bubble->SetAccessibleTitle(
      l10n_util::GetStringUTF16(IDS_CLASSIC_AVATAR_MENU_NAME));
  bubble->RegisterWindowClosingCallback(
      base::BindOnce(&AvatarButton::OnMenuClosed, weak_factory_.GetWeakPtr()));
  menu_.SetView(bubble->SetContentsView(
      std::make_unique<AvatarMenuView>(browser_view())));
  views::BubbleDialogDelegate::CreateBubbleDeprecated(
      std::move(bubble), views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET)
      ->Show();
}

void AvatarButton::OnMenuClosed() {
  menu_.SetView(nullptr);
  menu_closed_time_ = base::TimeTicks::Now();
}

void AvatarButton::PaintButtonContents(gfx::Canvas* canvas) {
  if (picture_.isNull()) {
    return;
  }
  if (is_photo_) {
    // Chrome 25's GetAvatarIconForTitleBar(): at the bottom, and it looks like
    // it's pressed into the frame.
    const int size =
        std::min({kAvatarHeight, kAvatarWidth, width(), height()}) - 2;
    if (size <= 2) {
      return;
    }
    const gfx::Rect bounds((width() - size) / 2, height() - size - 1, size,
                           size);
    canvas->DrawImageInt(
        gfx::ImageSkiaOperations::CreateResizedImage(
            picture_, skia::ImageOperations::RESIZE_BEST, bounds.size()),
        bounds.x(), bounds.y());
    canvas->FillRect(gfx::Rect(bounds.x(), bounds.bottom() - 1, size, 1),
                     kPhotoHighlight);
    canvas->FillRect(gfx::Rect(bounds.x(), bounds.y(), size, 1), kPhotoShadow);
    canvas->FillRect(gfx::Rect(bounds.x(), bounds.y() + 1, 1, size - 2),
                     kPhotoShadow);
    canvas->FillRect(gfx::Rect(bounds.right() - 1, bounds.y() + 1, 1, size - 2),
                     kPhotoShadow);
    return;
  }
  // In a maximized window it loses as much at the top as at the bottom.
  const int width = std::min(picture_.width(), this->width());
  const int height = picture_.height() * width / picture_.width();
  canvas->DrawImageInt(picture_, 0, 0, picture_.width(), picture_.height(),
                       (this->width() - width) / 2,
                       (this->height() - height + 1) / 2, width, height, false);
}

void AvatarButton::UpdatePicture() {
  ProfileAttributesStorage* const users = GetUsers();
  ProfileAttributesEntry* const user =
      users && browser_view() ? users->GetProfileAttributesWithPath(
                                    browser_view()->GetProfile()->GetPath())
                              : nullptr;
  if (!user) {
    return;
  }
  picture_ = GetPicture(*user, is_photo_);
  if (const std::u16string name = user->GetName(); !name.empty()) {
    GetViewAccessibility().SetName(name);
  }
  SchedulePaint();
}

void AvatarButton::OnUsersChanged() {
  if (parent()) {
    parent()->InvalidateLayout();
  }
  if (browser_view()) {
    browser_view()->InvalidateLayout();
  }
}

void AvatarButton::OnProfileAdded(const base::FilePath& profile_path) {
  OnUsersChanged();
}

void AvatarButton::OnProfileWasRemoved(const base::FilePath& profile_path,
                                       const std::u16string& profile_name) {
  OnUsersChanged();
}

void AvatarButton::OnProfileNameChanged(
    const base::FilePath& profile_path,
    const std::u16string& old_profile_name) {
  UpdatePicture();
}

void AvatarButton::OnProfileAvatarChanged(const base::FilePath& profile_path) {
  UpdatePicture();
}

void AvatarButton::OnProfileHighResAvatarLoaded(
    const base::FilePath& profile_path) {
  UpdatePicture();
}

void AvatarButton::OnProfileIsOmittedChanged(
    const base::FilePath& profile_path) {
  OnUsersChanged();
}

BEGIN_METADATA(AvatarButton)
END_METADATA

}  // namespace classic
