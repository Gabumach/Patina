// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_FRAME_CLASSIC_AVATAR_H_
#define CHROME_BROWSER_UI_VIEWS_FRAME_CLASSIC_AVATAR_H_

#include <memory>
#include <string>

#include "base/files/file_path.h"
#include "base/functional/callback.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/time/time.h"
#include "chrome/browser/profiles/profile_attributes_storage.h"
#include "chrome/browser/profiles/profile_attributes_storage_observer.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/view_observer.h"
#include "ui/views/view_tracker.h"

class BrowserView;

namespace classic {

// Chrome 16 to 32: with more than one user, the window has the user's picture
// left of the tabs. chrome://flags/#classic-avatar can change when. Incognito
// windows have the spy there, see ThemedBackground.
bool ShouldShowAvatar(const BrowserView* browser_view);

// Runs `changed` when `view` moves, hides or gets the focus. A button can't
// observe other views itself.
class ViewWatcher : public views::ViewObserver {
 public:
  ViewWatcher(views::View* view, base::RepeatingClosure changed);
  ViewWatcher(const ViewWatcher&) = delete;
  ViewWatcher& operator=(const ViewWatcher&) = delete;
  ~ViewWatcher() override;

  bool IsWatching(const views::View* view) const;

  // views::ViewObserver:
  void OnViewBoundsChanged(views::View* observed_view) override;
  void OnViewVisibilityChanged(views::View* observed_view,
                               views::View* starting_view,
                               bool visible) override;
  void OnViewFocused(views::View* observed_view) override;
  void OnViewBlurred(views::View* observed_view) override;
  void OnViewIsDeleting(views::View* observed_view) override;

 private:
  const base::RepeatingClosure changed_;
  base::ScopedObservation<views::View, views::ViewObserver> observation_{this};
};

// That picture. A click opens the menu with all users.
class AvatarButton : public views::Button,
                     public ProfileAttributesStorageObserver {
  METADATA_HEADER(AvatarButton, views::Button)

 public:
  explicit AvatarButton(BrowserView* browser_view);
  AvatarButton(const AvatarButton&) = delete;
  AvatarButton& operator=(const AvatarButton&) = delete;
  ~AvatarButton() override;

  // Shows or hides it and puts it next to the tabs. For the layout of the
  // window's frame, which is its parent.
  void UpdatePlace();

  void ShowMenu();

  // views::Button:
  void PaintButtonContents(gfx::Canvas* canvas) override;

  // ProfileAttributesStorageObserver:
  void OnProfileAdded(const base::FilePath& profile_path) override;
  void OnProfileWasRemoved(const base::FilePath& profile_path,
                           const std::u16string& profile_name) override;
  void OnProfileNameChanged(const base::FilePath& profile_path,
                            const std::u16string& old_profile_name) override;
  void OnProfileAvatarChanged(const base::FilePath& profile_path) override;
  void OnProfileHighResAvatarLoaded(
      const base::FilePath& profile_path) override;
  void OnProfileIsOmittedChanged(const base::FilePath& profile_path) override;

 private:
  BrowserView* browser_view();
  void UpdatePicture();
  // The number of users changed: the tabs may need another place too.
  void OnUsersChanged();
  void OnMenuClosed();

  views::ViewTracker browser_view_;
  views::ViewTracker menu_;
  base::TimeTicks menu_closed_time_;
  gfx::ImageSkia picture_;
  // A photo or one of today's pictures, not an old one.
  bool is_photo_ = false;
  base::ScopedObservation<ProfileAttributesStorage,
                          ProfileAttributesStorageObserver>
      users_observation_{this};
  // The tabs can get their place after the frame does.
  std::unique_ptr<ViewWatcher> tabs_watcher_;
  base::WeakPtrFactory<AvatarButton> weak_factory_{this};
};

}  // namespace classic

#endif  // CHROME_BROWSER_UI_VIEWS_FRAME_CLASSIC_AVATAR_H_
