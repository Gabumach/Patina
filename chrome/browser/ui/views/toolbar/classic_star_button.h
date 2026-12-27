// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_STAR_BUTTON_H_
#define CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_STAR_BUTTON_H_

#include "base/callback_list.h"
#include "base/memory/raw_ptr.h"
#include "base/scoped_observation.h"
#include "chrome/browser/ui/bookmarks/bookmark_tab_helper.h"
#include "chrome/browser/ui/bookmarks/bookmark_tab_helper_observer.h"
#include "chrome/browser/ui/views/toolbar/toolbar_button.h"
#include "content/public/browser/web_contents_observer.h"

class BrowserWindowInterface;

// Chrome 5: ToolbarStarToggle, the star at the left end of the address bar.
// Its pictures contain the bar's rounded left edge, so it has to touch the bar.
//
//   Chrome 5                             here
//   Browser::UpdateStarredStateFor...    URLStarredChanged()
//   SetToggled(starred)                  SetStarred()
//   ShowStarBubble() / is_bubble_...     OnBubbleCountChanged()
class ClassicStarButton : public ToolbarButton,
                          public BookmarkTabHelperObserver,
                          public content::WebContentsObserver {
  METADATA_HEADER(ClassicStarButton, ToolbarButton)

 public:
  explicit ClassicStarButton(BrowserWindowInterface* browser);
  ClassicStarButton(const ClassicStarButton&) = delete;
  ClassicStarButton& operator=(const ClassicStarButton&) = delete;
  ~ClassicStarButton() override;

  // Shows the star of this tab from now on. Can be null.
  void SetTab(content::WebContents* contents);

  // ToolbarButton:
  bool OnMousePressed(const ui::MouseEvent& event) override;

  // BookmarkTabHelperObserver:
  void URLStarredChanged(content::WebContents* web_contents,
                         bool starred) override;

  // content::WebContentsObserver:
  void WebContentsDestroyed() override;

 private:
  void ButtonPressed();
  void SetStarred(bool starred);
  void OnBubbleCountChanged(size_t count);
  void UpdatePictures();

  const raw_ptr<BrowserWindowInterface> browser_;
  bool starred_ = false;

  // The bookmark bubble is open.
  bool bubble_showing_ = false;

  // The mouse went down while the bubble was open. That closes the bubble, and
  // letting go of the button should not open it again.
  bool ignore_click_ = false;

  base::ScopedObservation<BookmarkTabHelper, BookmarkTabHelperObserver>
      starred_observation_{this};
  base::CallbackListSubscription bubble_subscription_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_STAR_BUTTON_H_
