// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The main menu of Chrome 66: AppMenuModel::Build() and
// ToolsMenuModel::Build().

#include <memory>
#include <utility>

#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/media/router/media_router_feature.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/recent_tabs_sub_menu_model.h"
#include "chrome/browser/ui/toolbar/app_menu_model.h"
#include "chrome/browser/ui/toolbar/bookmark_sub_menu_model.h"
#include "chrome/grit/branded_strings.h"
#include "chrome/grit/generated_resources.h"
#include "components/strings/grit/components_strings.h"
#include "ui/base/models/button_menu_item_model.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/menus/simple_menu_model.h"

void AppMenuModel::BuildClassic() {
  Profile* const profile = browser_->GetProfile();

  AddItemWithStringId(IDC_NEW_TAB, IDS_NEW_TAB);
  AddItemWithStringId(IDC_NEW_WINDOW, IDS_NEW_WINDOW);
  if (!profile->IsGuestSession()) {
    AddItemWithStringId(IDC_NEW_INCOGNITO_WINDOW, IDS_NEW_INCOGNITO_WINDOW);
  }
  AddSeparator(ui::NORMAL_SEPARATOR);

  if (!profile->IsOffTheRecord()) {
    auto recent_tabs =
        std::make_unique<RecentTabsSubMenuModel>(provider_, browser_);
    recent_tabs->RegisterLogMenuMetricsCallback(base::BindRepeating(
        &AppMenuModel::LogMenuMetrics, base::Unretained(this)));
    AddSubMenuWithStringId(kRecentTabsMenuPlaceholder, IDS_HISTORY_MENU,
                           recent_tabs.get());
    sub_menus_.push_back(std::move(recent_tabs));
  }
  AddItemWithStringId(IDC_SHOW_DOWNLOADS, IDS_SHOW_DOWNLOADS);
  if (!profile->IsGuestSession()) {
    bookmark_sub_menu_model_ =
        std::make_unique<BookmarkSubMenuModel>(this, browser_);
    AddSubMenuWithStringId(kBookmarksMenuPlaceholder,
                           IDS_CLASSIC25_BOOKMARKS_MENU,
                           bookmark_sub_menu_model_.get());
  }
  AddSeparator(ui::LOWER_SEPARATOR);

  // CreateZoomMenu() without its icon.
  zoom_menu_item_model_ =
      std::make_unique<ui::ButtonMenuItemModel>(IDS_ZOOM_MENU, this);
  zoom_menu_item_model_->AddGroupItemWithStringId(IDC_ZOOM_MINUS,
                                                  IDS_ZOOM_MINUS2);
  zoom_menu_item_model_->AddGroupItemWithStringId(IDC_ZOOM_PLUS,
                                                  IDS_ZOOM_PLUS2);
  zoom_menu_item_model_->AddImageItem(IDC_FULLSCREEN);
  AddButtonItem(kZoomMenuPlaceholder, zoom_menu_item_model_.get());
  AddSeparator(ui::UPPER_SEPARATOR);

  AddItemWithStringId(IDC_PRINT, IDS_PRINT);
  if (classic::Numbers().menu_has_cast &&
      media_router::MediaRouterEnabled(profile)) {
    AddItemWithStringId(IDC_ROUTE_MEDIA, IDS_MEDIA_ROUTER_MENU_ITEM_TITLE);
  }
  AddItemWithStringId(IDC_FIND, IDS_FIND);

  auto tools = std::make_unique<ui::SimpleMenuModel>(this);
  tools->AddItemWithStringId(IDC_SAVE_PAGE, IDS_SAVE_PAGE);
  tools->AddItemWithStringId(IDC_CREATE_SHORTCUT, IDS_ADD_TO_OS_LAUNCH_SURFACE);
  tools->AddSeparator(ui::NORMAL_SEPARATOR);
  tools->AddItemWithStringId(IDC_CLEAR_BROWSING_DATA, IDS_CLEAR_BROWSING_DATA);
  tools->AddItemWithStringId(IDC_MANAGE_EXTENSIONS,
                             IDS_CLASSIC_SHOW_EXTENSIONS);
  tools->AddItemWithStringId(IDC_TASK_MANAGER_APP_MENU, IDS_TASK_MANAGER);
  tools->AddSeparator(ui::NORMAL_SEPARATOR);
  tools->AddItemWithStringId(IDC_DEV_TOOLS, IDS_DEV_TOOLS);
  AddSubMenuWithStringId(kMoreToolsMenuPlaceholder, IDS_MORE_TOOLS_MENU,
                         tools.get());
  sub_menus_.push_back(std::move(tools));
  AddSeparator(ui::LOWER_SEPARATOR);

  CreateCutCopyPasteMenu();
  AddSeparator(ui::UPPER_SEPARATOR);

  AddItemWithStringId(IDC_OPTIONS, IDS_SETTINGS);
  AddItemWithStringId(IDC_ABOUT, IDS_ABOUT);
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItemWithStringId(IDC_EXIT, IDS_EXIT);
  uma_action_recorded_ = false;
}
