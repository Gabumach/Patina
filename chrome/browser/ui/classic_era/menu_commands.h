// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The names that the items of a menu have in an era's menus.json, and the code
// that turns such a list into a menu. See ui/classic/menus.h.
//
// A new item for menus.json is one line in one of the lists in
// menu_commands.cc. classic/MENUS.md is made from them: classic/update.py menus.

#ifndef CHROME_BROWSER_UI_CLASSIC_ERA_MENU_COMMANDS_H_
#define CHROME_BROWSER_UI_CLASSIC_ERA_MENU_COMMANDS_H_

#include <string>
#include <string_view>
#include <vector>

#include "base/functional/callback.h"
#include "ui/classic/menus.h"
#include "ui/menus/simple_menu_model.h"

class BrowserWindowInterface;
class GURL;

namespace classic {

struct EraData;

// Submenus and pages of a file get these numbers, one after the other. Between
// the commands and the menus in chrome_command_ids.h.
inline constexpr int kFirstOwnMenuCommand = 55000;

// The items that are more than a command. The browser has no number for them.
inline constexpr int kEditButtons = -101;
inline constexpr int kZoomButtons = -102;
inline constexpr int kHistoryMenu = -103;
inline constexpr int kBookmarksMenu = -104;
inline constexpr int kTabGroupsMenu = -105;
inline constexpr int kEncodingItem = -106;
inline constexpr int kSyncItem = -107;

struct MenuCommand {
  const char* name;
  int id;
  // For names that mean more than one, like the words that a spelling checker
  // suggests. 0: only `id`.
  int last_id = 0;
  // The text in the flat menus (Chrome 47 and newer) and in the older ones.
  // 0: whoever makes the menu knows it.
  int text = 0;
  int old_text = 0;
  bool is_check = false;
};

// Null if a menu can't have it.
const MenuCommand* FindMenuCommand(std::string_view menu,
                                   std::string_view name);

// For LoadEraWithPictures(): takes out the items that don't exist, and writes
// down what's wrong and what's missing.
void CheckMenus(EraData& era);

using OpenPage = base::RepeatingCallback<void(const GURL&)>;
// In a new tab. Null without a browser.
OpenPage OpenPageIn(BrowserWindowInterface* browser);

// For the menus that Chromium makes and that are only put in another order: the
// right-click menus. `model` has all the items that make sense at this place,
// with their names. `not_here` are names that share their command with another
// one, which is meant at this place. Does nothing if the era has no list.
void ArrangeMenu(std::string_view menu,
                 ui::SimpleMenuModel& model,
                 const OpenPage& open_page,
                 std::vector<std::string_view> not_here = {});

// For the menus that are made from the list alone: the ones of the buttons in
// the toolbar.
class MenuBuilder {
 public:
  virtual ~MenuBuilder() = default;

  void Build(const MenuList& list, ui::SimpleMenuModel& model);

 protected:
  // Adds a command, or one of the special items above with `label`, or nothing.
  // Without the line before it: see AddLine().
  virtual void Add(ui::SimpleMenuModel& model,
                   const MenuCommand& command,
                   const std::u16string& label) = 0;
  // A line that's needed before the next item.
  virtual void AddLine(ui::SimpleMenuModel& model, const MenuCommand* next);
  // The number for a submenu that has its own items.
  virtual int GetSubMenuId(const MenuCommand* command);
  virtual void Open(const GURL& url) = 0;

  int NextOwnId() { return next_id_++; }

 private:
  void BuildInto(const MenuList& list, ui::SimpleMenuModel& model);

  int next_id_ = kFirstOwnMenuCommand;
};

}  // namespace classic

#endif  // CHROME_BROWSER_UI_CLASSIC_ERA_MENU_COMMANDS_H_
