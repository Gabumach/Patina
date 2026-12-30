// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/toolbar/classic_toolbar_menus.h"

#include <utility>

#include "base/functional/bind.h"
#include "base/task/sequenced_task_runner.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "chrome/browser/ui/views/toolbar/classic_native_menu.h"
#include "chrome/browser/ui/views/toolbar/toolbar_view.h"
#include "chrome/common/webui_url_constants.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "components/bookmarks/common/bookmark_pref_names.h"
#include "components/prefs/pref_service.h"
#include "ui/base/accelerators/accelerator.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/base/window_open_disposition.h"
#include "ui/classic/look.h"
#include "ui/classic/menus.h"
#include "ui/gfx/geometry/point.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/menu_button_controller.h"
#include "ui/views/controls/menu/menu_runner.h"

ClassicToolbarMenuModel::ClassicToolbarMenuModel(ToolbarView* toolbar)
    : SimpleMenuModel(this), toolbar_(toolbar), browser_(toolbar->browser()) {}

ClassicToolbarMenuModel::~ClassicToolbarMenuModel() = default;

void ClassicToolbarMenuModel::BuildMenu(std::string_view menu) {
  if (const classic::MenuList* const list = classic::GetMenu(menu)) {
    Build(*list, *this);
  }
}

void ClassicToolbarMenuModel::Add(ui::SimpleMenuModel& model,
                                  const classic::MenuCommand& command,
                                  const std::u16string& label) {
  const auto add_command = [&](const char* name) {
    const classic::MenuCommand& other =
        *classic::FindMenuCommand(classic::kMainMenu, name);
    Add(model, other, l10n_util::GetStringUTF16(other.old_text));
  };
  const auto add_own = [&](bool enabled) {
    model.AddItem(NextOwnId(), label);
    const size_t index = model.GetItemCount() - 1;
    model.SetIsOwnItemAt(index);
    model.SetEnabledAt(index, enabled);
    return index;
  };

  switch (command.id) {
    // Windows' menus have no rows of buttons.
    case classic::kEditButtons:
      add_command("cut");
      add_command("copy");
      add_command("paste");
      return;
    case classic::kZoomButtons: {
      ui::SimpleMenuModel& zoom = *model.AddOwnSubMenu(NextOwnId(), label);
      for (const char* name :
           {"zoom_in", "zoom_normal", "zoom_out", "full_screen"}) {
        const classic::MenuCommand& item =
            *classic::FindMenuCommand(classic::kMainMenu, name);
        zoom.AddItem(item.id, l10n_util::GetStringUTF16(item.old_text));
      }
      return;
    }
    // Nor these submenus, which AppMenu fills.
    case classic::kHistoryMenu:
      model.AddItem(IDC_SHOW_HISTORY, label);
      return;
    case classic::kBookmarksMenu:
      model.AddItem(IDC_SHOW_BOOKMARK_MANAGER, label);
      return;
    case classic::kTabGroupsMenu:
      return;
    case classic::kEncodingItem:
      // 156 has no way left to choose it, it finds it out itself.
      add_own(/*enabled=*/false);
      return;
    case classic::kSyncItem:
      model.SetExecuteCallbackAt(
          add_own(!browser_->GetProfile()->IsOffTheRecord()),
          base::BindRepeating(
              [](base::WeakPtr<BrowserWindowInterface> browser,
                 int event_flags) {
                if (browser) {
                  chrome::ShowSettingsSubPage(browser.get(),
                                              chrome::kSyncSetupSubPage);
                }
              },
              browser_->GetWeakPtr()));
      return;
  }
  if (command.is_check) {
    model.AddCheckItem(command.id, label);
  } else {
    model.AddItem(command.id, label);
  }
}

void ClassicToolbarMenuModel::Open(const GURL& url) {
  browser_->OpenGURL(url, WindowOpenDisposition::NEW_FOREGROUND_TAB);
}

bool ClassicToolbarMenuModel::IsCommandIdChecked(int command_id) const {
  return command_id == IDC_SHOW_BOOKMARK_BAR &&
         browser_->GetProfile()->GetPrefs()->GetBoolean(
             bookmarks::prefs::kShowBookmarkBar);
}

bool ClassicToolbarMenuModel::IsCommandIdEnabled(int command_id) const {
  return chrome::IsCommandEnabled(browser_, command_id);
}

bool ClassicToolbarMenuModel::GetAcceleratorForCommandId(
    int command_id,
    ui::Accelerator* accelerator) const {
  if (command_id == IDC_HELP_PAGE_VIA_MENU) {
    command_id = IDC_HELP_PAGE_VIA_KEYBOARD;
  } else if (command_id == IDC_TASK_MANAGER_APP_MENU) {
    command_id = IDC_TASK_MANAGER_SHORTCUT;
  }
  return toolbar_->GetAcceleratorForCommandId(command_id, accelerator);
}

void ClassicToolbarMenuModel::ExecuteCommand(int command_id, int event_flags) {
  // Run it a moment later, when we're out of the button's click handler. "Exit"
  // deletes the button, the window and this.
  base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE,
      base::BindOnce(
          [](base::WeakPtr<BrowserWindowInterface> browser, int command_id) {
            if (browser) {
              chrome::ExecuteCommand(browser.get(), command_id);
            }
          },
          browser_->GetWeakPtr(), command_id));
}

gfx::Point GetClassicMenuPosition(const views::View* button) {
  // "The position of the menu depends on whether or not the locale is
  // right-to-left." Chrome 5: kDefaultMenuOffsetX and Y, -2 and -4.
  gfx::Point position = base::i18n::IsRTL()
                            ? button->GetLocalBounds().bottom_left()
                            : button->GetLocalBounds().bottom_right();
  position.Offset(base::i18n::IsRTL() ? 2 : -2, -4);
  views::View::ConvertPointToScreen(button, &position);
  return position;
}

// ClassicPageMenuButton ------------------------------------------------------

ClassicPageMenuButton::ClassicPageMenuButton(ToolbarView* toolbar)
    : ToolbarButton(PressedCallback()), toolbar_(toolbar) {
  // Opens on mouse down, like the wrench.
  auto controller = std::make_unique<views::MenuButtonController>(
      this,
      base::BindRepeating(&ClassicPageMenuButton::ShowMenu,
                          base::Unretained(this)),
      std::make_unique<views::Button::DefaultButtonControllerDelegate>(this));
  menu_button_controller_ = controller.get();
  SetButtonController(std::move(controller));

  SetClassicImages(IDR_MENU_PAGE_BUTTON, IDR_MENU_PAGE_BUTTON_H,
                   IDR_MENU_PAGE_BUTTON_P);
  SetTooltipText(l10n_util::GetStringUTF16(IDS_CLASSIC_PAGEMENU_TOOLTIP));
  GetViewAccessibility().SetName(
      l10n_util::GetStringUTF16(IDS_CLASSIC_ACCNAME_PAGE));
  GetViewAccessibility().SetHasPopup(ax::mojom::HasPopup::kMenu);

  // Chrome 5: Alt+E for this menu, Alt+F for the wrench. (156: both were the
  // same menu, see accelerator_table.cc.)
  AddAccelerator(ui::Accelerator(ui::VKEY_E, ui::EF_ALT_DOWN));
}

ClassicPageMenuButton::~ClassicPageMenuButton() = default;

bool ClassicPageMenuButton::AcceleratorPressed(
    const ui::Accelerator& accelerator) {
  ShowMenu();
  return true;
}

void ClassicPageMenuButton::ShowMenu() {
  if (!classic::GetMenu(classic::kPageButtonMenu)) {
    return;
  }
  if (!classic::HasOldMenus()) {
    modern_runner_.reset();
    modern_model_ = std::make_unique<ClassicToolbarMenuModel>(toolbar_);
    modern_model_->BuildMenu(classic::kPageButtonMenu);
    modern_runner_ = std::make_unique<views::MenuRunner>(
        modern_model_.get(), views::MenuRunner::HAS_MNEMONICS,
        base::BindRepeating(&ClassicPageMenuButton::OnModernMenuClosed,
                            base::Unretained(this)));
    pressed_ = menu_button_controller_->TakeLock();
    modern_runner_->RunMenuAt(
        GetWidget(), menu_button_controller_, GetAnchorBoundsInScreen(),
        views::MenuAnchorPosition::kTopRight, ui::mojom::MenuSourceType::kNone);
    return;
  }

  ClassicToolbarMenuModel model(toolbar_);
  model.BuildMenu(classic::kPageButtonMenu);
  RunClassicNativeMenu(menu_button_controller_, &model,
                       GetClassicMenuPosition(this));
}

void ClassicPageMenuButton::OnModernMenuClosed() {
  pressed_.reset();
}

BEGIN_METADATA(ClassicPageMenuButton)
END_METADATA
