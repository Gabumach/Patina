// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_TOOLBAR_MENUS_H_
#define CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_TOOLBAR_MENUS_H_

#include <memory>
#include <string>
#include <string_view>

#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "chrome/browser/ui/classic_era/menu_commands.h"
#include "chrome/browser/ui/views/toolbar/toolbar_button.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/views/controls/button/menu_button_controller.h"

class BrowserWindowInterface;
class ToolbarView;

namespace views {
class MenuRunner;
}

// The menus that Windows draws, from the era's menus.json. Both ask the browser's command list whether
// an item is available and what its shortcut is, and run the same commands as
// those shortcuts.
class ClassicToolbarMenuModel : public ui::SimpleMenuModel,
                                public ui::SimpleMenuModel::Delegate,
                                public classic::MenuBuilder {
 public:
  explicit ClassicToolbarMenuModel(ToolbarView* toolbar);
  ~ClassicToolbarMenuModel() override;

  // classic::kMainMenu or kPageButtonMenu.
  void BuildMenu(std::string_view menu);

  // ui::SimpleMenuModel::Delegate:
  bool IsCommandIdChecked(int command_id) const override;
  bool IsCommandIdEnabled(int command_id) const override;
  bool GetAcceleratorForCommandId(int command_id,
                                  ui::Accelerator* accelerator) const override;
  void ExecuteCommand(int command_id, int event_flags) override;

 private:
  // classic::MenuBuilder:
  void Add(ui::SimpleMenuModel& model,
           const classic::MenuCommand& command,
           const std::u16string& label) override;
  void Open(const GURL& url) override;

  const raw_ptr<ToolbarView> toolbar_;
  const raw_ptr<BrowserWindowInterface> browser_;
};

// Where Chrome 5 opened the menu of `button`.
// Chrome 5: MenuButton::Activate()
gfx::Point GetClassicMenuPosition(const views::View* button);

// The button with the sheet of paper, between the go button and the wrench.
class ClassicPageMenuButton : public ToolbarButton {
  METADATA_HEADER(ClassicPageMenuButton, ToolbarButton)

 public:
  explicit ClassicPageMenuButton(ToolbarView* toolbar);
  ~ClassicPageMenuButton() override;

  // ToolbarButton:
  bool AcceleratorPressed(const ui::Accelerator& accelerator) override;

 private:
  void ShowMenu();
  void OnModernMenuClosed();

  const raw_ptr<ToolbarView> toolbar_;
  raw_ptr<views::MenuButtonController> menu_button_controller_ = nullptr;

  // Only for a menu that 156 draws, chrome://flags/#classic-menus. The button
  // is pressed while it's open.
  std::unique_ptr<ClassicToolbarMenuModel> modern_model_;
  std::unique_ptr<views::MenuRunner> modern_runner_;
  std::unique_ptr<views::MenuButtonController::PressedLock> pressed_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_TOOLBAR_CLASSIC_TOOLBAR_MENUS_H_
