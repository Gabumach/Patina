// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/toolbar/classic_native_menu.h"

#include <windows.h>

#include <string>
#include <utility>
#include <vector>

#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/current_thread.h"
#include "ui/base/accelerators/accelerator.h"
#include "ui/base/models/menu_model.h"
#include "ui/display/win/screen_win.h"
#include "ui/gfx/geometry/point.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/menu_button_controller.h"
#include "ui/views/widget/widget.h"
#include "ui/views/win/hwnd_util.h"

namespace {

// Which item of which menu (submenus have their own model) an item in the
// Windows menu stands for. Its position in the list, plus 1, is its ID there.
using Items = std::vector<std::pair<ui::MenuModel*, size_t>>;

// Makes a Windows menu with the same items as `model`. A submenu belongs to the
// menu it's in, and is destroyed with it.
HMENU CreateMenuFromModel(ui::MenuModel* model, Items& items) {
  HMENU menu = ::CreatePopupMenu();
  for (size_t i = 0; i < model->GetItemCount(); ++i) {
    if (!model->IsVisibleAt(i)) {
      continue;
    }
    const ui::MenuModel::ItemType type = model->GetTypeAt(i);
    if (type == ui::MenuModel::TYPE_SEPARATOR) {
      ::AppendMenu(menu, MF_SEPARATOR, 0, nullptr);
      continue;
    }

    UINT flags = MF_STRING;
    if (!model->IsEnabledAt(i)) {
      flags |= MF_GRAYED;
    }
    if (type == ui::MenuModel::TYPE_CHECK && model->IsItemCheckedAt(i)) {
      flags |= MF_CHECKED;
    }

    // Windows puts what comes after a tab on the right side.
    std::u16string label = model->GetLabelAt(i);
    ui::Accelerator accelerator;
    if (model->GetAcceleratorAt(i, &accelerator)) {
      label += u"\t" + accelerator.GetShortcutText();
    }

    UINT_PTR id_or_submenu;
    if (type == ui::MenuModel::TYPE_SUBMENU) {
      flags |= MF_POPUP;
      id_or_submenu = reinterpret_cast<UINT_PTR>(
          CreateMenuFromModel(model->GetSubmenuModelAt(i), items));
    } else {
      items.emplace_back(model, i);
      id_or_submenu = items.size();
    }
    ::AppendMenu(menu, flags, id_or_submenu, base::as_wcstr(label));
  }
  return menu;
}

}  // namespace

void RunClassicNativeMenu(views::MenuButtonController* controller,
                          ui::MenuModel* model,
                          const gfx::Point& top_right) {
  views::Button* const button = controller->button();
  const HWND hwnd = views::HWNDForWidget(button->GetWidget());

  model->MenuWillShow();
  Items items;
  HMENU menu = CreateMenuFromModel(model, items);

  int command = 0;
  {
    // Draws the button as pressed for as long as this variable exists.
    auto pressed = controller->TakeLock();

    // TrackPopupMenuEx() only returns once the menu is closed. Until then
    // Windows handles the messages, and this tells Chrome to keep working in
    // the meantime, so pages go on loading and videos playing.
    base::CurrentThread::ScopedAllowApplicationTasksInNativeNestedLoop allow;
    const gfx::Point point =
        display::win::GetScreenWin()->DIPToScreenPoint(top_right);
    // If there is no room below the button, the menu goes above this area
    // instead of over it.
    TPMPARAMS params = {.cbSize = sizeof(params)};
    params.rcExclude = {point.x() - button->width(),
                        point.y() - button->height(), point.x(), point.y()};
    command = ::TrackPopupMenuEx(menu,
                                 TPM_RIGHTALIGN | TPM_TOPALIGN | TPM_VERTICAL |
                                     TPM_RETURNCMD | TPM_LEFTBUTTON,
                                 point.x(), point.y(), hwnd, &params);
  }
  ::DestroyMenu(menu);
  model->MenuWillClose();

  if (command) {
    const auto [item_model, index] = items[command - 1];
    item_model->ActivatedAt(index);
  }
}
