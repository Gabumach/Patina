// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The main menu of an era, from its menus.json.

#include <memory>
#include <utility>

#include "base/memory/raw_ref.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/media/router/media_router_feature.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "chrome/browser/ui/classic_era/menu_commands.h"
#include "chrome/browser/ui/tabs/recent_tabs_sub_menu_model.h"
#include "chrome/browser/ui/toolbar/app_menu_model.h"
#include "chrome/browser/ui/toolbar/bookmark_sub_menu_model.h"
#include "chrome/common/webui_url_constants.h"
#include "chrome/grit/generated_resources.h"
#include "components/saved_tab_groups/public/features.h"
#include "components/strings/grit/components_strings.h"
#include "ui/base/accelerators/accelerator.h"
#include "ui/base/models/button_menu_item_model.h"
#include "ui/classic/look.h"
#include "ui/classic/menus.h"
#include "ui/menus/simple_menu_model.h"

class AppMenuModel::ClassicBuilder : public classic::MenuBuilder {
 public:
  explicit ClassicBuilder(AppMenuModel& menu) : menu_(menu) {}

 private:
  Profile* profile() { return menu_->browser_->GetProfile(); }

  void Add(ui::SimpleMenuModel& model,
           const classic::MenuCommand& command,
           const std::u16string& label) override {
    const auto add_own = [&](bool enabled) {
      model.AddItem(NextOwnId(), label);
      const size_t index = model.GetItemCount() - 1;
      model.SetIsOwnItemAt(index);
      model.SetEnabledAt(index, enabled);
      return index;
    };

    switch (command.id) {
      case classic::kEditButtons:
        // The rows are only possible in the menu itself.
        if (&model == &*menu_) {
          menu_->CreateCutCopyPasteMenu();
          model.SetLabel(model.GetItemCount() - 1, label);
        }
        return;
      case classic::kZoomButtons:
        if (&model == &*menu_) {
          AddZoomButtons();
          model.SetLabel(model.GetItemCount() - 1, label);
        }
        return;
      case classic::kHistoryMenu: {
        if (profile()->IsOffTheRecord()) {
          return;
        }
        auto recent_tabs = std::make_unique<RecentTabsSubMenuModel>(
            menu_->provider_, menu_->browser_);
        recent_tabs->RegisterLogMenuMetricsCallback(base::BindRepeating(
            &AppMenuModel::LogMenuMetrics, base::Unretained(&*menu_)));
        model.AddSubMenu(kRecentTabsMenuPlaceholder, label, recent_tabs.get());
        menu_->sub_menus_.push_back(std::move(recent_tabs));
        return;
      }
      case classic::kBookmarksMenu:
        if (profile()->IsGuestSession()) {
          return;
        }
        menu_->bookmark_sub_menu_model_ =
            std::make_unique<BookmarkSubMenuModel>(&*menu_, menu_->browser_);
        model.AddSubMenu(kBookmarksMenuPlaceholder, label,
                         menu_->bookmark_sub_menu_model_.get());
        return;
      case classic::kTabGroupsMenu: {
        if (profile()->IsOffTheRecord()) {
          return;
        }
        // AppMenu fills it.
        auto groups = std::make_unique<ui::SimpleMenuModel>(&*menu_);
        model.AddSubMenu(kSavedTabGroupsMenuPlaceholder, label, groups.get());
        menu_->sub_menus_.push_back(std::move(groups));
        return;
      }
      case classic::kEncodingItem:
        // 156 has no way left to choose it, it finds it out itself.
        add_own(/*enabled=*/false);
        return;
      case classic::kSyncItem:
        model.SetExecuteCallbackAt(
            add_own(!profile()->IsOffTheRecord()),
            base::BindRepeating(
                [](BrowserWindowInterface* browser, int event_flags) {
                  chrome::ShowSettingsSubPage(browser,
                                              chrome::kSyncSetupSubPage);
                },
                menu_->browser_.get()));
        return;
      case IDC_NEW_INCOGNITO_WINDOW:
        if (profile()->IsGuestSession()) {
          return;
        }
        break;
      case IDC_ROUTE_MEDIA:
        if (!media_router::MediaRouterEnabled(profile())) {
          return;
        }
        break;
    }

    if (command.is_check) {
      model.AddCheckItem(command.id, label);
    } else {
      model.AddItem(command.id, label);
    }
    // These two have another number when you press a key.
    const int key_command =
        command.id == IDC_HELP_PAGE_VIA_MENU      ? IDC_HELP_PAGE_VIA_KEYBOARD
        : command.id == IDC_TASK_MANAGER_APP_MENU ? IDC_TASK_MANAGER_SHORTCUT
                                                  : 0;
    ui::Accelerator accelerator;
    if (key_command && menu_->provider_->GetAcceleratorForCommandId(
                           key_command, &accelerator)) {
      model.SetAcceleratorAt(model.GetItemCount() - 1, accelerator);
    }
  }

  // CreateZoomMenu() without its icon.
  void AddZoomButtons() {
    auto& row = menu_->zoom_menu_item_model_;
    row = std::make_unique<ui::ButtonMenuItemModel>(IDS_ZOOM_MENU, &*menu_);
    row->AddGroupItemWithStringId(IDC_ZOOM_MINUS, IDS_ZOOM_MINUS2);
    row->AddGroupItemWithStringId(IDC_ZOOM_PLUS, IDS_ZOOM_PLUS2);
    row->AddImageItem(IDC_FULLSCREEN);
    menu_->AddButtonItem(kZoomMenuPlaceholder, row.get());
  }

  void AddLine(ui::SimpleMenuModel& model,
               const classic::MenuCommand* next) override {
    // In the flat menus the lines touch the rows with buttons.
    ui::MenuSeparatorType type = ui::NORMAL_SEPARATOR;
    if (classic::HasFlatMenus() && &model == &*menu_) {
      if (next && (next->id == classic::kEditButtons ||
                   next->id == classic::kZoomButtons)) {
        type = ui::LOWER_SEPARATOR;
      } else if (model.GetTypeAt(model.GetItemCount() - 1) ==
                 ui::MenuModel::TYPE_BUTTON_ITEM) {
        type = ui::UPPER_SEPARATOR;
      }
    }
    model.AddSeparator(type);
  }

  int GetSubMenuId(const classic::MenuCommand* command) override {
    // AppMenu puts the bookmarks after the items.
    return command && command->id == classic::kBookmarksMenu &&
                   !profile()->IsGuestSession()
               ? kBookmarksMenuPlaceholder
               : MenuBuilder::GetSubMenuId(command);
  }

  void Open(const GURL& url) override {
    menu_->browser_->OpenGURL(url, WindowOpenDisposition::NEW_FOREGROUND_TAB);
  }

  const raw_ref<AppMenuModel> menu_;
};

void AppMenuModel::BuildClassic(const classic::MenuList& list) {
  classic_builder_ = std::make_unique<ClassicBuilder>(*this);
  classic_builder_->Build(list, *this);
  uma_action_recorded_ = false;
}
