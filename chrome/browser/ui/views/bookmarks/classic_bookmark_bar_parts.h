// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_BOOKMARKS_CLASSIC_BOOKMARK_BAR_PARTS_H_
#define CHROME_BROWSER_UI_VIEWS_BOOKMARKS_CLASSIC_BOOKMARK_BAR_PARTS_H_

#include <memory>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/background.h"
#include "ui/views/view.h"

// The pieces Chrome 5 built its bookmark bar from. bookmark_bar_view.cc puts
// them together.

class BookmarkBarView;
class BrowserView;

namespace views {
class LabelButton;
class LabelButtonBorder;
}  // namespace views

// The frame around a button on the bar: nothing at first, then a light frame
// that fades in under the mouse and a darker one while pressed.
// Chrome 5: TextButtonBorder.
std::unique_ptr<views::LabelButtonBorder> CreateClassicTextButtonBorder();

// Turns off 156's round highlight (the "ink drop") and turns on the fade.
void MakeClassicTextButton(views::LabelButton* button);

// A thin line at `x` that fades away at both ends.
// Chrome 5: DetachableToolbarView::PaintVerticalDivider().
void PaintClassicVerticalDivider(gfx::Canvas* canvas,
                                 const views::View& view,
                                 int x,
                                 int vertical_padding);

// What is behind the buttons. Pinned under the address bar it's more of the
// toolbar; on the new tab page it's a rounded box on a white page.
// Chrome 5: BookmarkExtensionBackground and DetachableToolbarView.
class ClassicBookmarkBarBackground : public views::Background {
 public:
  explicit ClassicBookmarkBarBackground(BrowserView* browser_view);
  ~ClassicBookmarkBarBackground() override;

  // views::Background:
  void Paint(gfx::Canvas* canvas, views::View* view) const override;

 private:
  const raw_ptr<BrowserView> browser_view_;
};

// The thin line before "Other bookmarks".
// Chrome 5: BookmarkBarView::ButtonSeparatorView.
class ClassicBookmarkBarSeparator : public views::View {
  METADATA_HEADER(ClassicBookmarkBarSeparator, views::View)

 public:
  ClassicBookmarkBarSeparator();
  ~ClassicBookmarkBarSeparator() override;

  // views::View:
  void OnPaint(gfx::Canvas* canvas) override;
};

// "For quick access, place your bookmarks here on the bookmarks bar." and the
// import link, shown while the bar has no bookmarks.
// Chrome 5: BookmarkBarInstructionsView.
class ClassicBookmarkBarInstructions : public views::View {
  METADATA_HEADER(ClassicBookmarkBarInstructions, views::View)

 public:
  explicit ClassicBookmarkBarInstructions(base::RepeatingClosure import);
  ~ClassicBookmarkBarInstructions() override;
};

#endif  // CHROME_BROWSER_UI_VIEWS_BOOKMARKS_CLASSIC_BOOKMARK_BAR_PARTS_H_
