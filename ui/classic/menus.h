// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// What's in the menus, in which order and under which name. In a file of the
// era, classic/eras/<era>/menus.json:
//
//   {
//     "main": [
//       "new_tab",
//       "-",
//       {"id": "about", "name": "About $brand{long}"},
//       {"name": "Tools", "items": ["task_manager", "developer_tools"]},
//       {"name": "Weather", "open": "https://example.com/"},
//     ],
//     "tab": ["reload", "close"],
//   }
//
// The names are in chrome/browser/ui/classic_era/menu_commands.cc, and in
// classic/MENUS.md for people.

#ifndef UI_CLASSIC_MENUS_H_
#define UI_CLASSIC_MENUS_H_

#include <string>
#include <string_view>
#include <vector>

#include "base/component_export.h"

namespace classic {

struct EraData;

inline constexpr char kMainMenu[] = "main";
// The menu of the second button, that Chrome 5 had.
inline constexpr char kPageButtonMenu[] = "page_button";
inline constexpr char kTabMenu[] = "tab";
// The right-click menus of a page, the address bar and a bookmark.
inline constexpr char kPageMenu[] = "page";
// The one of a page if you're in a text field.
inline constexpr char kTextFieldMenu[] = "text_field";
inline constexpr char kAddressBarMenu[] = "address_bar";
inline constexpr char kBookmarkMenu[] = "bookmark";

inline constexpr const char* kMenus[] = {
    kMainMenu, kPageButtonMenu, kTabMenu,
    kPageMenu, kTextFieldMenu,  kAddressBarMenu,
    kBookmarkMenu};

// Not commands: a line, and everything that the list doesn't mention.
inline constexpr char kMenuLine[] = "-";
inline constexpr char kMenuRest[] = "...";

struct COMPONENT_EXPORT(UI_CLASSIC) MenuItem {
  MenuItem();
  MenuItem(const MenuItem&);
  MenuItem& operator=(const MenuItem&);
  MenuItem(MenuItem&&);
  MenuItem& operator=(MenuItem&&);
  ~MenuItem();

  // A command, or empty for a submenu or a page.
  std::string id;
  // English, or the name of a text ("IDS_ABOUT"). Empty for the usual one.
  std::string name;
  // The page that it opens.
  std::string open;
  // A submenu.
  std::vector<MenuItem> items;
  bool has_items = false;
  bool has_shortcut = true;
  // "chrome", "chromium" or "own": only there with this brand.
  std::string brand;
};
using MenuList = std::vector<MenuItem>;

// One menu of a file.
struct COMPONENT_EXPORT(UI_CLASSIC) EraMenu {
  MenuList items;
  // The file and the menu, for messages.
  std::string where;
  // From the era itself, not from one it's based on.
  bool is_own = false;
};

// For LoadEra(): reads menus.json of the era and those it's based on.
void LoadMenus(EraData& era);

// Null if Chromium's own menu has to be shown.
COMPONENT_EXPORT(UI_CLASSIC) const MenuList* GetMenu(std::string_view menu);

// Whether the item belongs to the brand we have.
COMPONENT_EXPORT(UI_CLASSIC) bool IsForBrand(const MenuItem& item);

// MenuItem::name in the browser's language and with the brand in it. Not for
// IDS_... names.
COMPONENT_EXPORT(UI_CLASSIC) std::u16string GetMenuText(std::string_view name);

}  // namespace classic

#endif  // UI_CLASSIC_MENUS_H_
