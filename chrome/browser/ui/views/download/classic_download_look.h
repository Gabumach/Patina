// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_DOWNLOAD_CLASSIC_DOWNLOAD_LOOK_H_
#define CHROME_BROWSER_UI_VIEWS_DOWNLOAD_CLASSIC_DOWNLOAD_LOOK_H_

#include <string>

#include "base/callback_list.h"
#include "base/memory/raw_ptr.h"
#include "base/time/time.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/gfx/animation/slide_animation.h"
#include "ui/gfx/geometry/size.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/views/animation/animation_delegate_views.h"

namespace gfx {
class Canvas;
class FontList;
}  // namespace gfx

namespace views {
class Button;
class View;
}  // namespace views

// How a download on the shelf looked in Chrome 5 and 25: a box made of
// pictures, with a small button for the menu at its end. DownloadItemView does
// the work, this only draws it. The numbers and the drawing are from Chrome 5's
// download_item_view.cc and download_util.cc; Chrome 25 has the same ones with
// other pictures.
class ClassicDownloadLook : public views::AnimationDelegateViews {
 public:
  // The space for the name and the status.
  static constexpr int kTextWidth = 140;
  // The ring that shows the progress, and the file's icon inside it.
  static constexpr int kRingSize = 39;
  static constexpr int kIconOffset = 11;
  // Around the text of a warning, and between its buttons.
  static constexpr int kLabelPadding = 4;
  static constexpr int kButtonPadding = 5;

  struct Contents {
    std::u16string name;
    SkColor name_color;
    // Empty when there's nothing to say. Then the name is in the middle.
    std::u16string status;
    SkColor status_color;
    // From the icon manager, may be null.
    raw_ptr<const gfx::ImageSkia> icon;
    bool enabled = true;
    // 0-100, or negative if nobody knows. Then `running_time` turns the ring.
    bool in_progress = false;
    int percent_done = 0;
    base::TimeDelta running_time;
    // How visible the full ring is while it blinks at the end, 0-1.
    double complete_opacity = 0;
  };

  // `body` and `menu_button` are the invisible buttons of `item` that take the
  // clicks. Their state decides which pictures are used.
  ClassicDownloadLook(views::View* item,
                      views::Button* body,
                      views::Button* menu_button);
  ClassicDownloadLook(const ClassicDownloadLook&) = delete;
  ClassicDownloadLook& operator=(const ClassicDownloadLook&) = delete;
  ~ClassicDownloadLook() override;

  // The normal size, and one with something else than the ring and the text
  // between the box's edges.
  static gfx::Size GetSize(const gfx::FontList& font_list);
  static gfx::Size GetWarningSize(const gfx::FontList& font_list,
                                  const gfx::Size& contents,
                                  bool has_menu);
  // Windows used to say that a line of its normal font is 15 px high. 156
  // measures the same font itself and rounds up, that's 16.
  static int GetTextHeight(const gfx::FontList& font_list);
  static int GetLeftEdgeWidth();
  static int GetMenuWidth();

  // Puts the two buttons in their places.
  void Layout();

  void Paint(gfx::Canvas* canvas,
             const gfx::FontList& font_list,
             const Contents& contents,
             bool menu_open);
  // Only the box. What's in it are views, or drawn by the caller.
  void PaintWarningBox(gfx::Canvas* canvas,
                       const gfx::FontList& font_list,
                       bool has_menu,
                       bool menu_open);

  // views::AnimationDelegateViews:
  void AnimationProgressed(const gfx::Animation* animation) override;

 private:
  // `body` and the menu button have an animation for the mouse over them.
  void OnButtonStateChanged(views::Button* button,
                            gfx::SlideAnimation* hover_animation);

  void PaintBox(gfx::Canvas* canvas,
                int box_y,
                int box_height,
                bool is_warning,
                bool has_menu,
                bool menu_open);

  const raw_ptr<views::View> item_;
  const raw_ptr<views::Button> body_;
  const raw_ptr<views::Button> menu_button_;

  gfx::SlideAnimation body_hover_animation_{this};
  gfx::SlideAnimation menu_hover_animation_{this};
  base::CallbackListSubscription body_subscription_;
  base::CallbackListSubscription menu_subscription_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_DOWNLOAD_CLASSIC_DOWNLOAD_LOOK_H_
