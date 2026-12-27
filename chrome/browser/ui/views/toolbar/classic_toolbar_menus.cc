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
#include "ui/classic/look.h"
#include "ui/gfx/geometry/point.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/menu_button_controller.h"
#include "ui/views/controls/menu/menu_runner.h"

namespace {

// Two items that aren't in 156's command list (chrome_command_ids.h).
enum {
  // Always grey: 156 has no way left to choose a page's encoding, it finds it
  // out itself.
  kEncoding = 1,
  kSetUpSync,
};

// A line between the items of a submenu.
constexpr std::pair<int, int> kLine = {-1, -1};

}  // namespace

ClassicToolbarMenuModel::ClassicToolbarMenuModel(ToolbarView* toolbar)
    : SimpleMenuModel(this), toolbar_(toolbar), browser_(toolbar->browser()) {}

ClassicToolbarMenuModel::~ClassicToolbarMenuModel() = default;

void ClassicToolbarMenuModel::BuildPageMenu() {
  AddItemWithStringId(IDC_CREATE_SHORTCUT, IDS_CLASSIC_CREATE_SHORTCUTS);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(IDC_CUT, IDS_CLASSIC_CUT);
  AddItemWithStringId(IDC_COPY, IDS_CLASSIC_COPY);
  AddItemWithStringId(IDC_PASTE, IDS_CLASSIC_PASTE);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(IDC_FIND, IDS_CLASSIC_FIND);
  AddItemWithStringId(IDC_SAVE_PAGE, IDS_CLASSIC_SAVE_PAGE);
  AddItemWithStringId(IDC_PRINT, IDS_CLASSIC_PRINT);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddSubMenuWithItems(IDS_CLASSIC_ZOOM_MENU,
                      {{IDC_ZOOM_PLUS, IDS_CLASSIC_ZOOM_PLUS},
                       {IDC_ZOOM_NORMAL, IDS_CLASSIC_ZOOM_NORMAL},
                       {IDC_ZOOM_MINUS, IDS_CLASSIC_ZOOM_MINUS}});
  AddItemWithStringId(kEncoding, IDS_CLASSIC_ENCODING_MENU);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddSubMenuWithItems(IDS_CLASSIC_DEVELOPER_MENU,
                      {{IDC_VIEW_SOURCE, IDS_CLASSIC_VIEW_SOURCE},
                       {IDC_DEV_TOOLS, IDS_CLASSIC_DEV_TOOLS},
                       {IDC_DEV_TOOLS_CONSOLE, IDS_CLASSIC_DEV_TOOLS_CONSOLE},
                       {IDC_TASK_MANAGER_APP_MENU, IDS_CLASSIC_TASK_MANAGER}});
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(IDC_FEEDBACK, IDS_CLASSIC_REPORT_BUG);
}

void ClassicToolbarMenuModel::BuildWrenchMenu() {
  AddItemWithStringId(IDC_NEW_TAB, IDS_CLASSIC_NEW_TAB);
  AddItemWithStringId(IDC_NEW_WINDOW, IDS_CLASSIC_NEW_WINDOW);
  AddItemWithStringId(IDC_NEW_INCOGNITO_WINDOW,
                      IDS_CLASSIC_NEW_INCOGNITO_WINDOW);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddCheckItemWithStringId(IDC_SHOW_BOOKMARK_BAR,
                           IDS_CLASSIC_SHOW_BOOKMARK_BAR);
  AddItemWithStringId(IDC_FULLSCREEN, IDS_CLASSIC_FULLSCREEN);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(IDC_SHOW_HISTORY, IDS_CLASSIC_SHOW_HISTORY);
  AddItemWithStringId(IDC_SHOW_BOOKMARK_MANAGER, IDS_CLASSIC_BOOKMARK_MANAGER);
  AddItemWithStringId(IDC_SHOW_DOWNLOADS, IDS_CLASSIC_SHOW_DOWNLOADS);
  AddItemWithStringId(IDC_MANAGE_EXTENSIONS, IDS_CLASSIC_SHOW_EXTENSIONS);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(kSetUpSync, IDS_CLASSIC_SET_UP_SYNC);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(IDC_OPTIONS, IDS_CLASSIC_OPTIONS);
  AddItemWithStringId(IDC_ABOUT, IDS_CLASSIC_ABOUT);
  AddItemWithStringId(IDC_HELP_PAGE_VIA_MENU, IDS_CLASSIC_HELP_PAGE);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(IDC_EXIT, IDS_CLASSIC_EXIT);
}

void ClassicToolbarMenuModel::BuildSingleMenu() {
  AddItemWithStringId(IDC_NEW_TAB, IDS_CLASSIC_NEW_TAB);
  AddItemWithStringId(IDC_NEW_WINDOW, IDS_CLASSIC_NEW_WINDOW);
  AddItemWithStringId(IDC_NEW_INCOGNITO_WINDOW,
                      IDS_CLASSIC_NEW_INCOGNITO_WINDOW);
  // The bookmarks submenu isn't made with AddSubMenuWithItems() because of its
  // check mark and line.
  auto bookmarks = std::make_unique<ui::SimpleMenuModel>(this);
  bookmarks->AddCheckItemWithStringId(IDC_SHOW_BOOKMARK_BAR,
                                      IDS_CLASSIC25_SHOW_BOOKMARK_BAR);
  bookmarks->AddItemWithStringId(IDC_SHOW_BOOKMARK_MANAGER,
                                 IDS_CLASSIC_BOOKMARK_MANAGER);
  bookmarks->AddItemWithStringId(IDC_IMPORT_SETTINGS,
                                 IDS_CLASSIC25_IMPORT_SETTINGS);
  bookmarks->AddSeparator(ui::NORMAL_SEPARATOR);
  bookmarks->AddItemWithStringId(IDC_BOOKMARK_THIS_TAB,
                                 IDS_CLASSIC25_BOOKMARK_PAGE);
  AddSubMenuWithStringId(/*command_id=*/0, IDS_CLASSIC25_BOOKMARKS_MENU,
                         bookmarks.get());
  submenus_.push_back(std::move(bookmarks));
  AddSeparator(ui::NORMAL_SEPARATOR);
  // Chrome 25 had cut, copy and paste as three buttons in one row, and the zoom
  // the same way. A Windows menu can't, so here they're ordinary items.
  AddItemWithStringId(IDC_CUT, IDS_CLASSIC_CUT);
  AddItemWithStringId(IDC_COPY, IDS_CLASSIC_COPY);
  AddItemWithStringId(IDC_PASTE, IDS_CLASSIC_PASTE);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddSubMenuWithItems(IDS_CLASSIC_ZOOM_MENU,
                      {{IDC_ZOOM_PLUS, IDS_CLASSIC_ZOOM_PLUS},
                       {IDC_ZOOM_NORMAL, IDS_CLASSIC_ZOOM_NORMAL},
                       {IDC_ZOOM_MINUS, IDS_CLASSIC_ZOOM_MINUS},
                       {IDC_FULLSCREEN, IDS_CLASSIC_FULLSCREEN}});
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(IDC_SAVE_PAGE, IDS_CLASSIC_SAVE_PAGE);
  AddItemWithStringId(IDC_FIND, IDS_CLASSIC_FIND);
  AddItemWithStringId(IDC_PRINT, IDS_CLASSIC_PRINT);
  AddSubMenuWithItems(
      IDS_CLASSIC25_TOOLS_MENU,
      {{IDC_CREATE_SHORTCUT, IDS_CLASSIC_CREATE_SHORTCUTS},
       kLine,
       {IDC_MANAGE_EXTENSIONS, IDS_CLASSIC_SHOW_EXTENSIONS},
       {IDC_TASK_MANAGER_APP_MENU, IDS_CLASSIC_TASK_MANAGER},
       {IDC_CLEAR_BROWSING_DATA, IDS_CLASSIC25_CLEAR_BROWSING_DATA},
       kLine,
       {IDC_FEEDBACK, IDS_CLASSIC25_FEEDBACK},
       kLine,
       {kEncoding, IDS_CLASSIC_ENCODING_MENU},
       {IDC_VIEW_SOURCE, IDS_CLASSIC_VIEW_SOURCE},
       {IDC_DEV_TOOLS, IDS_CLASSIC_DEV_TOOLS},
       {IDC_DEV_TOOLS_CONSOLE, IDS_CLASSIC_DEV_TOOLS_CONSOLE}});
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(IDC_SHOW_HISTORY, IDS_CLASSIC_SHOW_HISTORY);
  AddItemWithStringId(IDC_SHOW_DOWNLOADS, IDS_CLASSIC_SHOW_DOWNLOADS);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(kSetUpSync, IDS_CLASSIC25_SIGN_IN);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(IDC_OPTIONS, IDS_CLASSIC25_SETTINGS);
  AddItemWithStringId(IDC_ABOUT, IDS_CLASSIC_ABOUT);
  AddItemWithStringId(IDC_HELP_PAGE_VIA_MENU, IDS_CLASSIC_HELP_PAGE);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(IDC_EXIT, IDS_CLASSIC_EXIT);
}

void ClassicToolbarMenuModel::AddSubMenuWithItems(
    int label_id,
    const std::vector<std::pair<int, int>>& items) {
  auto submenu = std::make_unique<ui::SimpleMenuModel>(this);
  for (const auto& [command_id, string_id] : items) {
    if (command_id == kLine.first) {
      submenu->AddSeparator(ui::NORMAL_SEPARATOR);
    } else {
      submenu->AddItemWithStringId(command_id, string_id);
    }
  }
  AddSubMenuWithStringId(/*command_id=*/0, label_id, submenu.get());
  submenus_.push_back(std::move(submenu));
}

bool ClassicToolbarMenuModel::IsCommandIdChecked(int command_id) const {
  return command_id == IDC_SHOW_BOOKMARK_BAR &&
         browser_->GetProfile()->GetPrefs()->GetBoolean(
             bookmarks::prefs::kShowBookmarkBar);
}

bool ClassicToolbarMenuModel::IsCommandIdEnabled(int command_id) const {
  switch (command_id) {
    case 0:  // Submenus.
      return true;
    case kEncoding:
      return false;
    case kSetUpSync:
      return !browser_->GetProfile()->IsOffTheRecord();
    default:
      return chrome::IsCommandEnabled(browser_, command_id);
  }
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
            if (!browser) {
              return;
            }
            if (command_id == kSetUpSync) {
              chrome::ShowSettingsSubPage(browser.get(),
                                          chrome::kSyncSetupSubPage);
            } else {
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
  if (!classic::HasOldMenus()) {
    modern_runner_.reset();
    modern_model_ = std::make_unique<ClassicToolbarMenuModel>(toolbar_);
    modern_model_->BuildPageMenu();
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
  model.BuildPageMenu();
  RunClassicNativeMenu(menu_button_controller_, &model,
                       GetClassicMenuPosition(this));
}

void ClassicPageMenuButton::OnModernMenuClosed() {
  pressed_.reset();
}

BEGIN_METADATA(ClassicPageMenuButton)
END_METADATA
