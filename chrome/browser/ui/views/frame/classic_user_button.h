// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_FRAME_CLASSIC_USER_BUTTON_H_
#define CHROME_BROWSER_UI_VIEWS_FRAME_CLASSIC_USER_BUTTON_H_

#include <string>

#include "base/files/file_path.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/time/time.h"
#include "chrome/browser/profiles/profile_attributes_storage.h"
#include "chrome/browser/profiles/profile_attributes_storage_observer.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/view_tracker.h"

class BrowserView;

namespace classic {

// Chrome 45 to 68: a small button in the title bar, next to the minimize
// button. With one user there's a figure on it, with more the user's name. A
// click opens a menu with that user, a right click one with the others too.
class UserButton : public views::LabelButton,
                   public ProfileAttributesStorageObserver {
  METADATA_HEADER(UserButton, views::LabelButton)

 public:
  explicit UserButton(BrowserView* browser_view);
  UserButton(const UserButton&) = delete;
  UserButton& operator=(const UserButton&) = delete;
  ~UserButton() override;

  // chrome://flags/#classic-avatar can turn it off.
  bool ShouldShow() const;

  // How much of the title bar it takes, 0 if it isn't there.
  int GetSpace() const;

  // Shows or hides it and puts it next to the window's own buttons. For the
  // layout of the window's frame, which is its parent.
  void UpdatePlace(const gfx::Rect& caption_buttons, bool buttons_on_the_left);

  void ShowMenu(bool with_other_users);

  // views::LabelButton:
  void PaintButtonContents(gfx::Canvas* canvas) override;
  gfx::Rect GetAnchorBoundsInScreen() const override;
  void AddedToWidget() override;
  void OnThemeChanged() override;

  // ProfileAttributesStorageObserver:
  void OnProfileAdded(const base::FilePath& profile_path) override;
  void OnProfileWasRemoved(const base::FilePath& profile_path,
                           const std::u16string& profile_name) override;
  void OnProfileNameChanged(const base::FilePath& profile_path,
                            const std::u16string& old_profile_name) override;
  void OnProfileAuthInfoChanged(const base::FilePath& profile_path) override;
  void OnProfileIsOmittedChanged(const base::FilePath& profile_path) override;

 private:
  enum class Style { kThemed, kGlass, kFlat };

  BrowserView* browser_view() const;
  Style GetStyle() const;
  // Chrome 66's: no box, only a round figure or the name.
  bool IsRound() const;
  SkColor GetRoundColor() const;
  int GetSpaceAfter() const;
  void OnPressed(const ui::Event& event);
  // Its text or figure. The tabs may need another place too.
  void Update();
  void OnMenuClosed();

  views::ViewTracker browser_view_;
  views::ViewTracker menu_;
  base::TimeTicks menu_closed_time_;
  base::ScopedObservation<ProfileAttributesStorage,
                          ProfileAttributesStorageObserver>
      users_observation_{this};
  base::WeakPtrFactory<UserButton> weak_factory_{this};
};

}  // namespace classic

#endif  // CHROME_BROWSER_UI_VIEWS_FRAME_CLASSIC_USER_BUTTON_H_
