// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/classic/menus.h"

#include <optional>
#include <utility>

#include "base/containers/contains.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/json/json_reader.h"
#include "base/memory/raw_ref.h"
#include "base/strings/strcat.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "ui/classic/brand.h"
#include "ui/classic/era_files.h"
#include "ui/classic/look.h"
#include "ui/classic/translations.h"

namespace classic {

namespace {

// Menus in menus in menus. Nobody needs more, and a file can come from anyone.
constexpr int kMaxDepth = 4;

// Reads one menu. What's wrong with an item goes to `problems`, and the rest of
// the menu still works.
class Reader {
 public:
  Reader(std::string where, std::vector<std::string>& problems)
      : where_(std::move(where)), problems_(problems) {}

  MenuList ReadList(const base::ListValue& list, int depth) {
    MenuList result;
    for (const base::Value& value : list) {
      if (std::optional<MenuItem> item = ReadItem(value, depth)) {
        result.push_back(*std::move(item));
      }
    }
    return result;
  }

 private:
  std::optional<MenuItem> ReadItem(const base::Value& value, int depth) {
    MenuItem item;
    if (value.is_string()) {
      item.id = value.GetString();
      return item;
    }
    if (!value.is_dict()) {
      return Problem("an item has to be \"a_name\" or {...}");
    }
    for (const auto [key, setting] : value.GetDict()) {
      if (key == "items") {
        if (!setting.is_list()) {
          return Problem("\"items\" has to be a list: [...]");
        }
        if (depth >= kMaxDepth) {
          return Problem("too many menus inside each other");
        }
        item.items = ReadList(setting.GetList(), depth + 1);
        item.has_items = true;
      } else if (key == "shortcut") {
        if (!setting.is_bool()) {
          return Problem("\"shortcut\" has to be true or false");
        }
        item.has_shortcut = setting.GetBool();
      } else if (!setting.is_string()) {
        return Problem("\"" + key + "\" has to be in quotes");
      } else if (key == "id") {
        item.id = setting.GetString();
      } else if (key == "name") {
        item.name = setting.GetString();
      } else if (key == "open") {
        item.open = setting.GetString();
      } else if (key == "brand") {
        item.brand = setting.GetString();
      } else {
        return Problem("an item can't have \"" + key + "\"");
      }
    }

    if (item.id.empty()) {
      if (item.name.empty()) {
        return Problem("an item needs an \"id\", or a \"name\"");
      }
      if (item.has_items == !item.open.empty()) {
        return Problem("\"" + item.name +
                       "\" needs one of these: \"id\", \"items\", \"open\"");
      }
    } else if (!item.open.empty()) {
      return Problem("\"" + item.id + "\" can't have \"open\" too");
    }
    // Anything else could do more than open a page.
    if (!item.open.empty() && !item.open.starts_with("https://") &&
        !item.open.starts_with("http://") &&
        !item.open.starts_with("chrome://")) {
      return Problem("\"" + item.open +
                     "\" has to start with https://, http:// or chrome://");
    }
    if (!item.brand.empty() && item.brand != "chrome" &&
        item.brand != "chromium" && item.brand != "own") {
      return Problem("\"brand\" has to be chrome, chromium or own");
    }
    return item;
  }

  std::nullopt_t Problem(const std::string& text) {
    problems_->push_back(where_ + text);
    return std::nullopt;
  }

  const std::string where_;
  const raw_ref<std::vector<std::string>> problems_;
};

}  // namespace

MenuItem::MenuItem() = default;
MenuItem::MenuItem(const MenuItem&) = default;
MenuItem& MenuItem::operator=(const MenuItem&) = default;
MenuItem::MenuItem(MenuItem&&) = default;
MenuItem& MenuItem::operator=(MenuItem&&) = default;
MenuItem::~MenuItem() = default;

void LoadMenus(EraData& era) {
  // The era we're based on first, so that ours replace its menus. And before
  // all of them Chrome 5, the only one with a page button: any era can turn
  // that on.
  std::vector<base::FilePath> folders = {ErasFolder().AppendASCII("5")};
  folders.insert(folders.end(), era.folders.rbegin(), era.folders.rend());
  for (const base::FilePath& folder : folders) {
    const bool is_default = &folder == &folders.front();
    const base::FilePath path = folder.AppendASCII("menus.json");
    std::string text;
    if (!base::ReadFileToString(path, &text)) {
      continue;
    }
    auto json = base::JSONReader::ReadAndReturnValueWithError(
        text, base::JSON_PARSE_CHROMIUM_EXTENSIONS |
                  base::JSON_ALLOW_TRAILING_COMMAS);
    if (!json.has_value() || !json->is_dict()) {
      era.menu_problems.push_back(
          path.AsUTF8Unsafe() + ": " +
          (json.has_value() ? "has to start with {" : json.error().ToString()));
      continue;
    }
    for (const auto [menu, list] : json->GetDict()) {
      if (is_default && menu != kPageButtonMenu) {
        continue;
      }
      const std::string where =
          base::StrCat({path.AsUTF8Unsafe(), ", \"", menu, "\": "});
      if (!base::Contains(kMenus, std::string_view(menu))) {
        era.menu_problems.push_back(where + "there's no such menu");
      } else if (!list.is_list()) {
        era.menu_problems.push_back(where + "has to be a list: [...]");
      } else {
        EraMenu& read = era.menu_lists[menu];
        read.items = Reader(where, era.menu_problems).ReadList(list.GetList(), 1);
        read.where = where;
        read.is_own = folder == era.folders.front();
      }
    }
  }
}

const MenuList* GetMenu(std::string_view menu) {
  if (!HasOldMenuItems()) {
    return nullptr;
  }
  const auto& lists = CurrentEra().menu_lists;
  const auto it = lists.find(std::string(menu));
  // An empty menu can't be closed again, or opened.
  return it == lists.end() || it->second.items.empty() ? nullptr
                                                       : &it->second.items;
}

bool IsForBrand(const MenuItem& item) {
  if (item.brand.empty()) {
    return true;
  }
  if (GetOwnBrand()) {
    return item.brand == "own";
  }
  return item.brand == (GetBrand() == Brand::kChrome ? "chrome" : "chromium");
}

std::u16string GetMenuText(std::string_view name) {
  return base::UTF8ToUTF16(PutBrandInPage(TranslatePageText(name)));
}

}  // namespace classic
