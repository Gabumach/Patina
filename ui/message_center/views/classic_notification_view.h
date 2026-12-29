// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_MESSAGE_CENTER_VIEWS_CLASSIC_NOTIFICATION_VIEW_H_
#define UI_MESSAGE_CENTER_VIEWS_CLASSIC_NOTIFICATION_VIEW_H_

#include <memory>
#include <string>
#include <vector>

#include "base/memory/raw_ptr.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/message_center/message_center_export.h"
#include "ui/message_center/views/message_view.h"

namespace gfx {
class ImageSkia;
}  // namespace gfx

namespace views {
class Button;
class ImageView;
class Label;
class MenuRunner;
class Painter;
}  // namespace views

namespace message_center {

// Where popups go and how wide they are, shadow included.
struct ClassicNotificationPlace {
  int width;
  int from_side;
  int from_bottom;
  int between;
  // They stay until somebody closes them.
  bool stays;
};
// Null: today's.
MESSAGE_CENTER_EXPORT const ClassicNotificationPlace*
GetClassicNotificationPlace();

// The popups of old Chromes, see `notification_style` in era_numbers.h.
//
// 5 and 25: balloon_view.cc. A small page with a bar under or over it. The page
// was HTML, here it's labels in the same places.
// 47 and 66: notification_view.cc, a white card with a big icon.
class MESSAGE_CENTER_EXPORT ClassicNotificationView
    : public MessageView,
      public ui::SimpleMenuModel::Delegate {
  METADATA_HEADER(ClassicNotificationView, MessageView)

 public:
  // `style` is `notification_style`, not 0.
  ClassicNotificationView(const Notification& notification, int style);
  ClassicNotificationView(const ClassicNotificationView&) = delete;
  ClassicNotificationView& operator=(const ClassicNotificationView&) = delete;
  ~ClassicNotificationView() override;

  // MessageView:
  void UpdateWithNotification(const Notification& notification) override;
  NotificationControlButtonsView* GetControlButtonsView() const override;
  void OnPaint(gfx::Canvas* canvas) override;
  void OnThemeChanged() override;
  ui::Cursor GetCursor(const ui::MouseEvent& event) override;
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  void Layout(PassKey) override;

  // ui::SimpleMenuModel::Delegate:
  void ExecuteCommand(int command_id, int event_flags) override;

 protected:
  // MessageView:
  void UpdateBackgroundPainter() override;

 private:
  bool IsBalloon() const { return style_ < 47; }

  // Makes the parts new for what `notification` has.
  void CreateParts(const Notification& notification);
  views::Label* AddLabel(const std::u16string& text,
                         const gfx::FontList& font,
                         SkColor color,
                         int max_lines);

  // Puts everything in its place if `apply`. Returns the height of the whole
  // popup.
  int PlaceParts(bool apply) const;
  int PlaceBalloon(bool apply) const;
  int PlaceCard(bool apply) const;

  void ShowMenu();

  const int style_;

  // Behind the texts and pictures: opaque, so that the texts have ClearType.
  raw_ptr<views::View> page_ = nullptr;
  raw_ptr<views::View> icon_background_ = nullptr;
  raw_ptr<views::ImageView> icon_ = nullptr;
  raw_ptr<views::Label> title_ = nullptr;
  raw_ptr<views::Label> message_ = nullptr;
  raw_ptr<views::Label> context_ = nullptr;
  raw_ptr<views::View> progress_ = nullptr;
  raw_ptr<views::ImageView> image_ = nullptr;
  gfx::Size image_size_;
  std::vector<raw_ptr<views::View>> action_buttons_;

  // Over the page, for the line around it.
  raw_ptr<views::View> frame_ = nullptr;
  raw_ptr<views::Label> source_ = nullptr;
  raw_ptr<views::Button> options_ = nullptr;
  raw_ptr<views::Button> close_ = nullptr;

  std::u16string source_text_;
  bool has_settings_ = false;

  std::unique_ptr<ui::SimpleMenuModel> menu_model_;
  std::unique_ptr<views::MenuRunner> menu_runner_;
};

}  // namespace message_center

#endif  // UI_MESSAGE_CENTER_VIEWS_CLASSIC_NOTIFICATION_VIEW_H_
