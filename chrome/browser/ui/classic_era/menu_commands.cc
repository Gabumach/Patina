// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/classic_era/menu_commands.h"

#include <algorithm>
#include <iterator>
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include "base/containers/contains.h"
#include "base/containers/span.h"
#include "base/functional/bind.h"
#include "base/strings/strcat.h"
#include "base/strings/string_util.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/classic_era/text_names.h"
#include "chrome/grit/branded_strings.h"
#include "chrome/grit/generated_resources.h"
#include "components/strings/grit/components_strings.h"
#include "components/tabs/public/tab_context_menu_command.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/window_open_disposition.h"
#include "ui/classic/era_files.h"
#include "ui/classic/look.h"
#include "ui/touch_selection/touch_editing_controller.h"
#include "ui/views/controls/textfield/textfield.h"
#include "url/gurl.h"

namespace classic {

namespace {

// ---- The names. What's behind // is the explanation in classic/MENUS.md.

// The main menu and the one of the page button.
constexpr MenuCommand kMainCommands[] = {
    {"new_tab", IDC_NEW_TAB, 0, IDS_NEW_TAB, IDS_CLASSIC_NEW_TAB},
    {"new_window", IDC_NEW_WINDOW, 0, IDS_NEW_WINDOW, IDS_CLASSIC_NEW_WINDOW},
    {"new_incognito_window", IDC_NEW_INCOGNITO_WINDOW, 0,
     IDS_NEW_INCOGNITO_WINDOW, IDS_CLASSIC_NEW_INCOGNITO_WINDOW},
    {"reopen_closed_tab", IDC_RESTORE_TAB, 0, IDS_RESTORE_TAB, IDS_RESTORE_TAB},
    {"edit_buttons", kEditButtons, 0, IDS_EDIT2,
     IDS_EDIT2},  // The row "Edit" with the buttons Cut, Copy and Paste
    {"zoom_buttons", kZoomButtons, 0, IDS_ZOOM_MENU2,
     IDS_CLASSIC_ZOOM_MENU},  // The row "Zoom" with - 100% + and full screen
    {"cut", IDC_CUT, 0, IDS_CUT, IDS_CLASSIC_CUT},
    {"copy", IDC_COPY, 0, IDS_COPY, IDS_CLASSIC_COPY},
    {"paste", IDC_PASTE, 0, IDS_PASTE, IDS_CLASSIC_PASTE},
    {"find", IDC_FIND, 0, IDS_FIND, IDS_CLASSIC_FIND},
    {"save_page", IDC_SAVE_PAGE, 0, IDS_SAVE_PAGE, IDS_CLASSIC_SAVE_PAGE},
    {"print", IDC_PRINT, 0, IDS_PRINT, IDS_CLASSIC_PRINT},
    {"zoom_in", IDC_ZOOM_PLUS, 0, IDS_ZOOM_PLUS, IDS_CLASSIC_ZOOM_PLUS},
    {"zoom_normal", IDC_ZOOM_NORMAL, 0, IDS_ZOOM_NORMAL,
     IDS_CLASSIC_ZOOM_NORMAL},
    {"zoom_out", IDC_ZOOM_MINUS, 0, IDS_ZOOM_MINUS, IDS_CLASSIC_ZOOM_MINUS},
    {"full_screen", IDC_FULLSCREEN, 0, IDS_FULLSCREEN, IDS_CLASSIC_FULLSCREEN},
    {"translate", IDC_SHOW_TRANSLATE, 0, IDS_SHOW_TRANSLATE,
     IDS_SHOW_TRANSLATE},
    {"cast", IDC_ROUTE_MEDIA, 0, IDS_MEDIA_ROUTER_MENU_ITEM_TITLE,
     IDS_MEDIA_ROUTER_MENU_ITEM_TITLE},
    {"history", IDC_SHOW_HISTORY, 0, IDS_CLASSIC_SHOW_HISTORY,
     IDS_CLASSIC_SHOW_HISTORY},
    {"history_menu", kHistoryMenu, 0, IDS_HISTORY_MENU,
     IDS_HISTORY_MENU},  // History as a submenu, with the closed tabs
    {"downloads", IDC_SHOW_DOWNLOADS, 0, IDS_SHOW_DOWNLOADS,
     IDS_CLASSIC_SHOW_DOWNLOADS},
    {"bookmarks_menu", kBookmarksMenu, 0, IDS_CLASSIC25_BOOKMARKS_MENU,
     IDS_CLASSIC25_BOOKMARKS_MENU},  // The submenu with the bookmarks. "items"
                                     // is what comes before them
    {"bookmark_manager", IDC_SHOW_BOOKMARK_MANAGER, 0, IDS_BOOKMARK_MANAGER,
     IDS_CLASSIC_BOOKMARK_MANAGER},
    {"show_bookmarks_bar", IDC_SHOW_BOOKMARK_BAR, 0,
     IDS_CLASSIC25_SHOW_BOOKMARK_BAR, IDS_CLASSIC_SHOW_BOOKMARK_BAR,
     /*is_check=*/true},
    {"bookmark_page", IDC_BOOKMARK_THIS_TAB, 0, IDS_BOOKMARK_THIS_TAB,
     IDS_CLASSIC25_BOOKMARK_PAGE},
    {"bookmark_all_tabs", IDC_BOOKMARK_ALL_TABS, 0, IDS_BOOKMARK_ALL_TABS,
     IDS_BOOKMARK_ALL_TABS},
    {"import_bookmarks", IDC_IMPORT_SETTINGS, 0, IDS_IMPORT_SETTINGS_MENU_LABEL,
     IDS_CLASSIC25_IMPORT_SETTINGS},
    {"tab_groups_menu", kTabGroupsMenu, 0, IDS_SAVED_TAB_GROUPS_MENU,
     IDS_SAVED_TAB_GROUPS_MENU},  // The submenu with the saved tab groups
    {"extensions", IDC_MANAGE_EXTENSIONS, 0, IDS_CLASSIC_SHOW_EXTENSIONS,
     IDS_CLASSIC_SHOW_EXTENSIONS},
    {"passwords", IDC_VIEW_PASSWORDS, 0, IDS_VIEW_PASSWORDS,
     IDS_VIEW_PASSWORDS},
    {"create_shortcut", IDC_CREATE_SHORTCUT, 0, IDS_ADD_TO_OS_LAUNCH_SURFACE,
     IDS_CLASSIC_CREATE_SHORTCUTS},
    {"task_manager", IDC_TASK_MANAGER_APP_MENU, 0, IDS_TASK_MANAGER,
     IDS_CLASSIC_TASK_MANAGER},
    {"clear_data", IDC_CLEAR_BROWSING_DATA, 0, IDS_CLEAR_BROWSING_DATA,
     IDS_CLASSIC25_CLEAR_BROWSING_DATA},
    {"encoding", kEncodingItem, 0, IDS_CLASSIC_ENCODING_MENU,
     IDS_CLASSIC_ENCODING_MENU},  // Always gray: the browser finds it out
    {"view_source", IDC_VIEW_SOURCE, 0, IDS_VIEW_SOURCE,
     IDS_CLASSIC_VIEW_SOURCE},
    {"developer_tools", IDC_DEV_TOOLS, 0, IDS_DEV_TOOLS, IDS_CLASSIC_DEV_TOOLS},
    {"javascript_console", IDC_DEV_TOOLS_CONSOLE, 0, IDS_DEV_TOOLS_CONSOLE,
     IDS_CLASSIC_DEV_TOOLS_CONSOLE},
    {"report_issue", IDC_FEEDBACK, 0, IDS_CLASSIC25_FEEDBACK,
     IDS_CLASSIC25_FEEDBACK},
    {"search_tabs", IDC_TAB_SEARCH, 0, IDS_TAB_SEARCH_MENU,
     IDS_TAB_SEARCH_MENU},
    {"name_window", IDC_NAME_WINDOW, 0, IDS_NAME_WINDOW, IDS_NAME_WINDOW},
    {"reading_mode", IDC_SHOW_READING_MODE_SIDE_PANEL, 0,
     IDS_SHOW_READING_MODE_SIDE_PANEL, IDS_SHOW_READING_MODE_SIDE_PANEL},
    {"performance", IDC_PERFORMANCE, 0, IDS_SHOW_PERFORMANCE,
     IDS_SHOW_PERFORMANCE},
    {"qr_code", IDC_QRCODE_GENERATOR, 0, IDS_APP_MENU_CREATE_QR_CODE,
     IDS_APP_MENU_CREATE_QR_CODE},
    {"sign_in", kSyncItem, 0, IDS_CLASSIC25_SIGN_IN,
     IDS_CLASSIC25_SIGN_IN},  // Opens the settings for signing in and sync
    {"settings", IDC_OPTIONS, 0, IDS_SETTINGS, IDS_CLASSIC25_SETTINGS},
    {"about", IDC_ABOUT, 0, IDS_ABOUT, IDS_CLASSIC_ABOUT},
    {"help", IDC_HELP_PAGE_VIA_MENU, 0, IDS_HELP_PAGE, IDS_CLASSIC_HELP_PAGE},
    {"exit", IDC_EXIT, 0, IDS_EXIT, IDS_CLASSIC_EXIT},
};

// The right-click menu of a tab.
constexpr MenuCommand kTabCommands[] = {
    {"new_tab", IDC_NEW_TAB},
    {"new_tab_to_right", tabs::CommandNewTabToRight},
    {"reload", tabs::CommandReload},
    {"duplicate", tabs::CommandDuplicate},
    {"pin", tabs::CommandTogglePinned},
    {"mute", tabs::CommandToggleSiteMuted},
    {"add_to_group", tabs::CommandAddToNewGroup},
    {"remove_from_group", tabs::CommandRemoveFromGroup},
    {"move_to_new_window", tabs::CommandMoveTabsToNewWindow},
    {"close", tabs::CommandCloseTab},
    {"close_others", tabs::CommandCloseOtherTabs},
    {"close_to_right", tabs::CommandCloseTabsToRight},
    {"reopen_closed_tab", IDC_RESTORE_TAB},
    {"bookmark_all_tabs", IDC_BOOKMARK_ALL_TABS},
};

// The right-click menu of a page and of what's in it. Which items there are
// depends on where you click.
constexpr MenuCommand kPageCommands[] = {
    {"spelling_suggestions", IDC_SPELLCHECK_SUGGESTION_0,
     IDC_SPELLCHECK_LANGUAGES_FIRST - 1},
    {"spelling_suggestion_web",
     IDC_CONTENT_CONTEXT_SPELLING_SUGGESTION},  // From Google's spelling checker
    {"no_spelling_suggestions", IDC_CONTENT_CONTEXT_NO_SPELLING_SUGGESTIONS},
    {"add_to_dictionary", IDC_SPELLCHECK_ADD_TO_DICTIONARY},
    {"open_link_in_new_tab", IDC_CONTENT_CONTEXT_OPENLINKNEWTAB},
    {"open_link_in_new_window", IDC_CONTENT_CONTEXT_OPENLINKNEWWINDOW},
    {"open_link_in_incognito", IDC_CONTENT_CONTEXT_OPENLINKOFFTHERECORD},
    {"open_link_as_user", IDC_CONTENT_CONTEXT_OPENLINKINPROFILE},
    {"open_link_with", IDC_CONTENT_CONTEXT_OPENLINKWITH},
    {"save_link", IDC_CONTENT_CONTEXT_SAVELINKAS},
    {"copy_link", IDC_CONTENT_CONTEXT_COPYLINKLOCATION},
    {"copy_link_text", IDC_CONTENT_CONTEXT_COPYLINKTEXT},
    {"load_image", IDC_CONTENT_CONTEXT_LOAD_IMAGE},
    {"save_image", IDC_CONTENT_CONTEXT_SAVEIMAGEAS},
    {"copy_image_address", IDC_CONTENT_CONTEXT_COPYIMAGELOCATION},
    {"copy_image", IDC_CONTENT_CONTEXT_COPYIMAGE},
    {"open_image_in_new_tab", IDC_CONTENT_CONTEXT_OPENIMAGENEWTAB},
    {"search_image", IDC_CONTENT_CONTEXT_SEARCHWEBFORIMAGE},
    {"search_image_google", IDC_CONTENT_CONTEXT_SEARCHLENSFORIMAGE},
    {"media_loop", IDC_CONTENT_CONTEXT_LOOP},
    {"media_controls", IDC_CONTENT_CONTEXT_CONTROLS},
    {"save_media", IDC_CONTENT_CONTEXT_SAVEAVAS},
    {"copy_media_address", IDC_CONTENT_CONTEXT_COPYAVLOCATION},
    {"open_media_in_new_tab", IDC_CONTENT_CONTEXT_OPENAVNEWTAB},
    {"picture_in_picture", IDC_CONTENT_CONTEXT_PICTUREINPICTURE},
    {"rotate_right", IDC_CONTENT_CONTEXT_ROTATECW},  // Of a plugin
    {"rotate_left", IDC_CONTENT_CONTEXT_ROTATECCW},  // Of a plugin
    {"save_plugin", IDC_CONTENT_CONTEXT_SAVEPLUGINAS},
    {"undo", IDC_CONTENT_CONTEXT_UNDO},
    {"redo", IDC_CONTENT_CONTEXT_REDO},
    {"cut", IDC_CONTENT_CONTEXT_CUT},
    {"copy", IDC_CONTENT_CONTEXT_COPY},
    {"paste", IDC_CONTENT_CONTEXT_PASTE},
    {"paste_plain", IDC_CONTENT_CONTEXT_PASTE_AND_MATCH_STYLE},
    {"delete", IDC_CONTENT_CONTEXT_DELETE},
    {"spelling_menu", IDC_SPELLCHECK_MENU},
    {"writing_direction_menu", IDC_WRITING_DIRECTION_MENU},
    {"select_all", IDC_CONTENT_CONTEXT_SELECTALL},
    {"go_to_address", IDC_CONTENT_CONTEXT_GOTOURL},  // If the selected text is
                                                     // an address
    {"search_web", IDC_CONTENT_CONTEXT_SEARCHWEBFOR},  // For the selected text
    {"back", IDC_BACK},
    {"forward", IDC_FORWARD},
    {"reload", IDC_RELOAD},
    {"exit_full_screen", IDC_CONTENT_CONTEXT_EXIT_FULLSCREEN},
    {"save_page", IDC_SAVE_PAGE},
    {"print", IDC_PRINT},
    {"print_selection", IDC_PRINT},  // Only the selected text
    {"cast", IDC_ROUTE_MEDIA},
    {"cast_video", IDC_ROUTE_MEDIA},  // When you click a video
    {"qr_code", IDC_CONTENT_CONTEXT_GENERATE_QR_CODE},
    {"translate", IDC_CONTENT_CONTEXT_TRANSLATE},
    {"page_items", IDC_CONTENT_CONTEXT_CUSTOM_FIRST,
     IDC_EXTENSIONS_CONTEXT_CUSTOM_FIRST - 1},  // Items that a page adds
    {"extension_items", IDC_EXTENSIONS_CONTEXT_CUSTOM_FIRST,
     IDC_CONTENT_CONTEXT_OPENLINKNEWTAB - 1},  // Items that extensions add
    {"view_source", IDC_VIEW_SOURCE},
    {"page_info", IDC_CLASSIC_VIEW_PAGE_INFO},
    {"reload_frame", IDC_CONTENT_CONTEXT_RELOADFRAME},
    {"view_frame_source", IDC_CONTENT_CONTEXT_VIEWFRAMESOURCE},
    {"reload_app", IDC_CONTENT_CONTEXT_RELOAD_PACKAGED_APP},
    {"restart_app", IDC_CONTENT_CONTEXT_RESTART_PACKAGED_APP},
    {"inspect_background_page", IDC_CONTENT_CONTEXT_INSPECTBACKGROUNDPAGE},
    {"inspect", IDC_CONTENT_CONTEXT_INSPECTELEMENT},
};

// The right-click menu of the address bar.
constexpr MenuCommand kAddressBarCommands[] = {
    {"undo", views::Textfield::kUndo},
    {"cut", std::to_underlying(ui::TouchEditable::MenuCommands::kCut)},
    {"copy", std::to_underlying(ui::TouchEditable::MenuCommands::kCopy)},
    {"paste", std::to_underlying(ui::TouchEditable::MenuCommands::kPaste)},
    {"paste_and_go", IDC_PASTE_AND_GO},
    {"delete", views::Textfield::kDelete},
    {"select_all",
     std::to_underlying(ui::TouchEditable::MenuCommands::kSelectAll)},
    {"search_engines", IDC_EDIT_SEARCH_ENGINES},
    {"show_full_addresses", IDC_SHOW_FULL_URLS},
};

// The right-click menu of a bookmark, a folder or the bookmarks bar.
constexpr MenuCommand kBookmarkCommands[] = {
    {"open", IDC_BOOKMARK_BAR_OPEN_ALL},  // In a new tab. All, for a folder
    {"open_in_new_window", IDC_BOOKMARK_BAR_OPEN_ALL_NEW_WINDOW},
    {"open_in_incognito", IDC_BOOKMARK_BAR_OPEN_ALL_INCOGNITO},
    {"open_in_tab_group",
     IDC_BOOKMARK_BAR_OPEN_ALL_NEW_TAB_GROUP},  // Only for a folder
    {"edit", IDC_BOOKMARK_BAR_EDIT},
    {"rename", IDC_BOOKMARK_BAR_RENAME_FOLDER},  // Only for a folder
    {"cut", IDC_CUT},
    {"copy", IDC_COPY},
    {"paste", IDC_PASTE},
    {"delete", IDC_BOOKMARK_BAR_REMOVE},
    {"add_page", IDC_BOOKMARK_BAR_ADD_NEW_BOOKMARK},
    {"add_folder", IDC_BOOKMARK_BAR_NEW_FOLDER},
    {"bookmark_manager", IDC_BOOKMARK_MANAGER},
    {"show_apps", IDC_BOOKMARK_BAR_SHOW_APPS_SHORTCUT},
    {"show_bar", IDC_BOOKMARK_BAR_ALWAYS_SHOW},
};

// ---- End of the names.

base::span<const MenuCommand> CommandsOf(std::string_view menu) {
  if (menu == kTabMenu) {
    return kTabCommands;
  }
  if (menu == kPageMenu || menu == kTextFieldMenu) {
    return kPageCommands;
  }
  if (menu == kAddressBarMenu) {
    return kAddressBarCommands;
  }
  if (menu == kBookmarkMenu) {
    return kBookmarkCommands;
  }
  return kMainCommands;
}

bool IsRightClickMenu(std::string_view menu) {
  return menu != kMainMenu && menu != kPageButtonMenu;
}

// The name from the file, or null if it doesn't say one.
std::optional<std::u16string> LabelFromFile(const MenuItem& item) {
  if (item.name.empty()) {
    return std::nullopt;
  }
  if (item.name.starts_with("IDS_")) {
    const std::optional<int> id = FindTextId(item.name);
    return id ? l10n_util::GetStringUTF16(*id) : std::u16string();
  }
  return GetMenuText(item.name);
}

// Takes out what doesn't work. The items stay the ones of one brand: each of
// them can have its own "about".
void CheckList(std::string_view menu,
               const EraMenu& file,
               MenuList& list,
               std::set<std::string>& used,
               EraData& era) {
  std::erase_if(list, [&](MenuItem& item) {
    const auto problem = [&](const std::string& text) {
      era.menu_problems.push_back(file.where + text);
      return true;
    };
    if (item.name.starts_with("IDS_") && !FindTextId(item.name)) {
      return problem("there's no text " + item.name);
    }
    if (item.id == kMenuLine) {
      return false;
    }
    if (item.id == kMenuRest && !IsRightClickMenu(menu)) {
      return problem("\"...\" only works in the right-click menus");
    }
    if (!item.id.empty()) {
      if (item.id != kMenuRest && !FindMenuCommand(menu, item.id)) {
        return problem("there's no \"" + item.id + "\"");
      }
      for (const char* brand : {"chrome", "chromium", "own"}) {
        if ((item.brand.empty() || item.brand == brand) &&
            !used.insert(item.id + "|" + brand).second) {
          return problem("\"" + item.id + "\" is there twice");
        }
      }
    }
    if (item.has_items) {
      CheckList(menu, file, item.items, used, era);
    }
    return false;
  });
}

bool IsBuiltInEra(const std::string& name) {
  static constexpr std::string_view kBuiltIn[] = {"5", "14", "25", "47", "66"};
  return base::Contains(kBuiltIn, std::string_view(name));
}

// Puts the items of a menu in the file's order.
class Arranger {
 public:
  Arranger(std::string_view menu,
           const MenuList& list,
           OpenPage open_page,
           std::vector<std::string_view> not_here)
      : menu_(menu),
        open_page_(std::move(open_page)),
        not_here_(std::move(not_here)) {
    FindMentioned(list);
  }

  void Arrange(const MenuList& list, ui::SimpleMenuModel& model) {
    items_ = model.TakeItems();
    taken_.assign(items_.size(), false);
    AddList(list, model);
  }

 private:
  // Before anything moves: "..." can come first.
  void FindMentioned(const MenuList& list) {
    for (const MenuItem& item : list) {
      if (!IsForBrand(item)) {
        continue;
      }
      if (const MenuCommand* const command = FindMenuCommand(menu_, item.id)) {
        mentioned_.push_back(command);
      }
      FindMentioned(item.items);
    }
  }

  static bool Matches(const MenuCommand& command, int id) {
    return id >= command.id && id <= std::max(command.id, command.last_id);
  }

  void AddList(const MenuList& list, ui::SimpleMenuModel& model) {
    bool needs_line = false;
    const auto add_line = [&] {
      if (needs_line && model.GetItemCount()) {
        model.AddSeparator(ui::NORMAL_SEPARATOR);
      }
      needs_line = false;
    };

    for (const MenuItem& item : list) {
      if (!IsForBrand(item) || base::Contains(not_here_, item.id)) {
        continue;
      }
      if (item.id == kMenuLine) {
        needs_line = true;
      } else if (item.id == kMenuRest) {
        for (size_t i = 0; i < items_.size(); ++i) {
          if (items_[i].type == ui::MenuModel::TYPE_SEPARATOR) {
            needs_line = true;
          } else if (!taken_[i] &&
                     std::ranges::none_of(
                         mentioned_, [&](const MenuCommand* command) {
                           return Matches(*command, items_[i].command_id);
                         })) {
            add_line();
            Take(i, model);
          }
        }
      } else if (item.has_items) {
        // Only if there's something in it, which depends on where you click.
        const std::u16string label = LabelFromFile(item).value_or(u"");
        const bool needed_line = needs_line;
        add_line();
        ui::SimpleMenuModel* const submenu =
            model.AddOwnSubMenu(next_id_++, label);
        AddList(item.items, *submenu);
        if (!submenu->GetItemCount()) {
          model.RemoveItemAt(model.GetItemCount() - 1);
          if (needed_line && model.GetItemCount()) {
            model.RemoveItemAt(model.GetItemCount() - 1);
          }
          needs_line = needed_line;
        }
      } else if (!item.open.empty()) {
        if (!open_page_) {
          continue;
        }
        add_line();
        model.AddItem(next_id_++, LabelFromFile(item).value_or(u""));
        const size_t index = model.GetItemCount() - 1;
        model.SetIsOwnItemAt(index);
        model.SetExecuteCallbackAt(
            index, base::BindRepeating(
                       [](const OpenPage& open_page, const GURL& url,
                          int event_flags) { open_page.Run(url); },
                       open_page_, GURL(item.open)));
      } else if (const MenuCommand* const command =
                     FindMenuCommand(menu_, item.id)) {
        for (size_t i = 0; i < items_.size(); ++i) {
          if (taken_[i] ||
              items_[i].type == ui::MenuModel::TYPE_SEPARATOR ||
              !Matches(*command, items_[i].command_id)) {
            continue;
          }
          add_line();
          Take(i, model);
          const size_t index = model.GetItemCount() - 1;
          if (const auto label = LabelFromFile(item);
              label && !command->last_id) {
            model.SetFixedLabelAt(index, *label);
          }
          if (!item.has_shortcut) {
            model.SetHasNoAcceleratorAt(index);
          }
        }
      }
    }
  }

  void Take(size_t i, ui::SimpleMenuModel& model) {
    taken_[i] = true;
    model.AddTakenItem(std::move(items_[i]));
  }

  const std::string_view menu_;
  const OpenPage open_page_;
  const std::vector<std::string_view> not_here_;
  std::vector<const MenuCommand*> mentioned_;
  std::vector<ui::SimpleMenuModel::Item> items_;
  std::vector<bool> taken_;
  int next_id_ = kFirstOwnMenuCommand;
};

}  // namespace

const MenuCommand* FindMenuCommand(std::string_view menu,
                                   std::string_view name) {
  const base::span<const MenuCommand> commands = CommandsOf(menu);
  const auto it = std::ranges::find(commands, name, &MenuCommand::name);
  return it == commands.end() ? nullptr : &*it;
}

void CheckMenus(EraData& era) {
  for (auto& [menu, file] : era.menu_lists) {
    std::set<std::string> used;
    CheckList(menu, file, file.items, used, era);
    // Whoever made the built-in ones left them out on purpose. And an empty one
    // is Chromium's own menu.
    if (!file.is_own || IsBuiltInEra(era.name) || file.items.empty() ||
        base::Contains(file.items, kMenuRest, &MenuItem::id)) {
      continue;
    }
    std::vector<std::string> missing;
    for (const MenuCommand& command : CommandsOf(menu)) {
      if (std::ranges::none_of(used, [&](const std::string& name) {
            return name.starts_with(base::StrCat({command.name, "|"}));
          })) {
        missing.push_back(command.name);
      }
    }
    if (!missing.empty()) {
      era.menu_notes.push_back(
          base::StrCat({"Not in \"", menu,
                        "\": ", base::JoinString(missing, ", ")}));
    }
  }
}

OpenPage OpenPageIn(BrowserWindowInterface* browser) {
  if (!browser) {
    return OpenPage();
  }
  return base::BindRepeating(
      [](base::WeakPtr<BrowserWindowInterface> window, const GURL& url) {
        if (window) {
          window->OpenGURL(url, WindowOpenDisposition::NEW_FOREGROUND_TAB);
        }
      },
      browser->GetWeakPtr());
}

void ArrangeMenu(std::string_view menu,
                 ui::SimpleMenuModel& model,
                 const OpenPage& open_page,
                 std::vector<std::string_view> not_here) {
  if (const MenuList* const list = GetMenu(menu)) {
    Arranger(menu, *list, open_page, std::move(not_here))
        .Arrange(*list, model);
  }
}

void MenuBuilder::Build(const MenuList& list, ui::SimpleMenuModel& model) {
  BuildInto(list, model);
}

void MenuBuilder::AddLine(ui::SimpleMenuModel& model, const MenuCommand* next) {
  model.AddSeparator(ui::NORMAL_SEPARATOR);
}

int MenuBuilder::GetSubMenuId(const MenuCommand* command) {
  return NextOwnId();
}

void MenuBuilder::BuildInto(const MenuList& list, ui::SimpleMenuModel& model) {
  bool needs_line = false;
  for (const MenuItem& item : list) {
    if (!IsForBrand(item)) {
      continue;
    }
    if (item.id == kMenuLine) {
      needs_line = true;
      continue;
    }
    // Both menus have the same commands.
    const MenuCommand* const command = FindMenuCommand(kMainMenu, item.id);
    if (!command && !item.id.empty()) {
      continue;
    }

    std::u16string label;
    if (const auto from_file = LabelFromFile(item)) {
      label = *from_file;
    } else if (command) {
      label = l10n_util::GetStringUTF16(HasFlatMenus() ? command->text
                                                       : command->old_text);
    }

    const size_t count = model.GetItemCount();
    const bool has_line = needs_line && count;
    if (has_line) {
      AddLine(model, command);
    }
    const size_t index = model.GetItemCount();
    if (item.has_items) {
      ui::SimpleMenuModel* const submenu =
          model.AddOwnSubMenu(GetSubMenuId(command), label);
      BuildInto(item.items, *submenu);
    } else if (command) {
      Add(model, *command, label);
    } else {
      model.AddItem(NextOwnId(), label);
      model.SetIsOwnItemAt(index);
      // This lives as long as the menu.
      model.SetExecuteCallbackAt(
          index, base::BindRepeating(
                     [](MenuBuilder* builder, const GURL& url,
                        int event_flags) { builder->Open(url); },
                     base::Unretained(this), GURL(item.open)));
    }

    if (model.GetItemCount() == index) {
      // It isn't there, like the history in an incognito window.
      if (has_line) {
        model.RemoveItemAt(index - 1);
      }
      continue;
    }
    needs_line = false;
    if (!item.has_shortcut) {
      model.SetHasNoAcceleratorAt(index);
    }
  }
}

}  // namespace classic
