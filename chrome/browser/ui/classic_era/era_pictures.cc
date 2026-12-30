// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/classic_era/era_pictures.h"

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/containers/adapters.h"
#include "base/files/file_enumerator.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/logging.h"
#include "base/no_destructor.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "build/build_config.h"
#include "chrome/browser/ui/classic_era/era_pictures_47.h"
#include "chrome/browser/ui/classic_era/era_pictures_66.h"
#include "chrome/grit/branded_strings.h"
#include "chrome/grit/browser_resources.h"
#include "chrome/grit/chrome_unscaled_resources.h"
#include "chrome/grit/theme_resources.h"
#include "chrome/grit/theme_resources_map.h"
#include "chrome/grit/webui_theme_resources_map.h"
#include "components/grit/components_resources.h"
#include "components/grit/components_scaled_resources.h"
#include "components/strings/grit/components_branded_strings.h"
#include "ui/classic/brand.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_files.h"
#include "ui/resources/grit/ui_resources.h"
#include "ui/resources/grit/ui_resources_map.h"

#if BUILDFLAG(IS_WIN)
#include <windows.h>
#endif

namespace classic {

namespace {

// eras/47/pictures/tab_close.png replaces IDR_TAB_CLOSE.
void LoadPictureFiles(EraData& era) {
  std::map<std::string, int> ids;
  for (const webui::ResourcePath& resource : kThemeResources) {
    ids[base::ToLowerASCII(resource.path)] = resource.id;
  }
  for (const webui::ResourcePath& resource : kUiResources) {
    ids[base::ToLowerASCII(resource.path)] = resource.id;
  }
  for (const webui::ResourcePath& resource : kWebuiThemeResources) {
    ids[base::ToLowerASCII(resource.path)] = resource.id;
  }
  // The era we're based on first, so that ours replace its pictures.
  for (const base::FilePath& folder : base::Reversed(era.folders)) {
    base::FileEnumerator files(folder.AppendASCII("pictures"),
                               /*recursive=*/false, base::FileEnumerator::FILES,
                               FILE_PATH_LITERAL("*.png"));
    for (base::FilePath file = files.Next(); !file.empty();
         file = files.Next()) {
      if (IsFileOfBrand(file)) {
        continue;  // FileForBrand() finds these.
      }
      const std::string name =
          base::ToLowerASCII(file.BaseName().RemoveExtension().AsUTF8Unsafe());
      const auto it = ids.find("idr_" + name);
      std::string png;
      if (it == ids.end()) {
        era.problems.push_back(file.AsUTF8Unsafe() +
                               ": there's no picture IDR_" +
                               base::ToUpperASCII(name));
      } else if (!base::ReadFileToString(FileForBrand(file), &png) ||
                 !png.starts_with("\x89PNG")) {
        era.problems.push_back(file.AsUTF8Unsafe() + ": isn't a PNG");
      } else {
        era.picture_files[it->second] = std::move(png);
      }
    }
  }
  // Its own logos. The other files in there are for pages.
  if (era.own_brand) {
    constexpr std::pair<const char*, int> kLogos[] = {
        {"product_logo.png", IDR_PRODUCT_LOGO},
        {"product_logo_16.png", IDR_PRODUCT_LOGO_16},
        {"product_logo_32.png", IDR_PRODUCT_LOGO_32},
        {"product_logo_48.png", IDR_BRAND_CHROMIUM5_PRODUCT_LOGO_48},
        {"product_logo_48.png", IDR_PRODUCT_LOGO_64},
        {"product_logo_256.png", IDR_PRODUCT_LOGO_128},
        {"product_logo_256.png", IDR_PRODUCT_LOGO_256},
        {"product_logo_name_22.png", IDR_PRODUCT_LOGO_NAME_22},
        {"product_logo_name_22_white.png", IDR_PRODUCT_LOGO_NAME_22_WHITE}};
    for (const auto& [file, id] : kLogos) {
      std::string png;
      if (base::ReadFileToString(era.own_brand->folder.AppendASCII(file),
                                 &png)) {
        era.picture_files[id] = std::move(png);
      }
    }
  }
}

// The logos, for the brand and the era. The files are in
// chrome/app/theme/default_100_percent/classic/<era>/<brand>/.
void AddLogos(EraData& era) {
  const auto ReplacePicture = [&era](int chromium_id, int brand_id) {
    era.pictures[chromium_id] = brand_id;
  };
// `BIG` is the biggest there was.
#define USE_LOGOS(BRAND, BIG)                                                 \
  ReplacePicture(IDR_PRODUCT_LOGO, IDR_BRAND_##BRAND##_PRODUCT_LOGO);         \
  ReplacePicture(IDR_PRODUCT_LOGO_WHITE,                                      \
                 IDR_BRAND_##BRAND##_PRODUCT_LOGO_WHITE);                     \
  ReplacePicture(IDR_PRODUCT_LOGO_16, IDR_BRAND_##BRAND##_PRODUCT_LOGO_16);   \
  ReplacePicture(IDR_PRODUCT_LOGO_32, IDR_BRAND_##BRAND##_PRODUCT_LOGO_32);   \
  ReplacePicture(kLogo48, IDR_BRAND_##BRAND##_PRODUCT_LOGO_48);               \
  ReplacePicture(IDR_PRODUCT_LOGO_64, IDR_BRAND_##BRAND##_PRODUCT_LOGO_48);   \
  ReplacePicture(IDR_PRODUCT_LOGO_128,                                        \
                 IDR_BRAND_##BRAND##_PRODUCT_LOGO_##BIG);                     \
  ReplacePicture(IDR_PRODUCT_LOGO_256,                                        \
                 IDR_BRAND_##BRAND##_PRODUCT_LOGO_##BIG);                     \
  ReplacePicture(IDR_PRODUCT_LOGO_NAME_22,                                    \
                 IDR_BRAND_##BRAND##_PRODUCT_LOGO_NAME_22);                   \
  ReplacePicture(IDR_PRODUCT_LOGO_NAME_22_WHITE,                              \
                 IDR_BRAND_##BRAND##_PRODUCT_LOGO_NAME_22_WHITE);             \
  ReplacePicture(IDR_PRODUCT_LOGO_SVG, IDR_BRAND_##BRAND##_PRODUCT_LOGO_SVG); \
  ReplacePicture(IDR_PRODUCT_LOGO_ANIMATION_SVG,                              \
                 IDR_BRAND_##BRAND##_PRODUCT_LOGO_SVG)

  constexpr int kLogo48 = IDR_BRAND_CHROMIUM5_PRODUCT_LOGO_48;
  const bool chrome = era.brand == Brand::kChrome;
  switch (era.built_in) {
    case Era::kChrome5:
      if (chrome) {
        USE_LOGOS(CHROME5, 48);
        ReplacePicture(IDR_CLASSIC_ABOUT_BACKGROUND,
                       IDR_BRAND_CHROME5_ABOUT_BACKGROUND);
      } else {
        USE_LOGOS(CHROMIUM5, 256);
      }
      break;
    case Era::kChrome25:
    case Era::kChrome47:
    case Era::kChrome66:
      if (chrome) {
        USE_LOGOS(CHROME25, 256);
      } else {
        USE_LOGOS(CHROMIUM25, 256);
      }
      break;
  }
#undef USE_LOGOS
  // The flat ones, since 2015.
  if (era.built_in == Era::kChrome47 || era.built_in == Era::kChrome66) {
    AddLogos66(era, chrome);
  }

  // Chrome 5 had no store yet.
  if (chrome) {
    ReplacePicture(IDR_WEBSTORE_ICON, IDR_BRAND_CHROME25_WEBSTORE_ICON);
    ReplacePicture(IDR_WEBSTORE_ICON_16, IDR_BRAND_CHROME25_WEBSTORE_ICON_16);
    ReplacePicture(IDR_WEBSTORE_ICON_32, IDR_BRAND_CHROME25_WEBSTORE_ICON_32);
  } else {
    ReplacePicture(IDR_WEBSTORE_ICON, IDR_BRAND_CHROMIUM25_WEBSTORE_ICON);
    ReplacePicture(IDR_WEBSTORE_ICON_16, IDR_BRAND_CHROMIUM25_WEBSTORE_ICON_16);
    ReplacePicture(IDR_WEBSTORE_ICON_32, IDR_BRAND_CHROMIUM25_WEBSTORE_ICON_32);
    if (era.built_in == Era::kChrome66) {
      AddChromiumStoreIcons66(era);
    }
  }
}

// The names of the texts, made from Chrome's own by brand_texts.py.
void SetTexts() {
  static base::NoDestructor<std::vector<int>> long_name([] {
    std::vector<int> ids = {
#include "chrome/browser/ui/classic_era/brand_texts.inc"
    };
    std::ranges::sort(ids);
    return ids;
  }());
  // A folder in the Start menu. A real Chrome can have one of its own there.
  static constexpr int kNever[] = {IDS_APP_SHORTCUTS_SUBDIR_NAME};
  SetBrandTexts(*long_name, kNever);
}

// "IDS_NEW_TAB_TITLE" -> its number. The list is sorted by name.
struct TextId {
  std::string_view name;
  int id;
};
constexpr TextId kTextIds[] = {
#include "chrome/browser/ui/classic_era/text_ids.inc"
};

void FindTexts(EraData& era) {
  for (const auto& [name, text] : era.named_texts) {
    const auto it = std::ranges::lower_bound(kTextIds, std::string_view(name),
                                             {}, &TextId::name);
    if (it != std::end(kTextIds) && it->name == name) {
      era.texts[it->id] = text;
    } else {
      // Not a problem to stop for: Chromium renames and removes texts.
      LOG(ERROR) << "Classic: there's no text " << name;
    }
  }
}

void AddBuiltInPictures(EraData& era) {
  const auto ReplacePicture = [&era](int chrome5_id, int era_id) {
    era.pictures[chrome5_id] = era_id;
  };
  switch (era.built_in) {
    case Era::kChrome5:
      // The names in the code are already Chrome 5's.
      break;
    case Era::kChrome66:
      // What isn't in this list is Chrome 25's.
    case Era::kChrome47:
    case Era::kChrome25:
      // One line per picture that Chrome 25 had its own version of. The files
      // are in chrome/app/theme/default_100_percent/classic/25/ and their names
      // in chrome/app/theme/theme_resources.grd. Pictures that only Chrome 25
      // has are used by their own name where they're drawn.

      // The toolbar's buttons. The wrench became three lines.
      ReplacePicture(IDR_BACK, IDR_ERA25_BACK);
      ReplacePicture(IDR_BACK_D, IDR_ERA25_BACK_D);
      ReplacePicture(IDR_BACK_H, IDR_ERA25_BACK_H);
      ReplacePicture(IDR_BACK_P, IDR_ERA25_BACK_P);
      ReplacePicture(IDR_FORWARD, IDR_ERA25_FORWARD);
      ReplacePicture(IDR_FORWARD_D, IDR_ERA25_FORWARD_D);
      ReplacePicture(IDR_FORWARD_H, IDR_ERA25_FORWARD_H);
      ReplacePicture(IDR_FORWARD_P, IDR_ERA25_FORWARD_P);
      ReplacePicture(IDR_RELOAD, IDR_ERA25_RELOAD);
      ReplacePicture(IDR_RELOAD_H, IDR_ERA25_RELOAD_H);
      ReplacePicture(IDR_RELOAD_P, IDR_ERA25_RELOAD_P);
      ReplacePicture(IDR_STOP, IDR_ERA25_STOP);
      ReplacePicture(IDR_STOP_H, IDR_ERA25_STOP_H);
      ReplacePicture(IDR_STOP_P, IDR_ERA25_STOP_P);
      ReplacePicture(IDR_HOME, IDR_ERA25_HOME);
      ReplacePicture(IDR_HOME_H, IDR_ERA25_HOME_H);
      ReplacePicture(IDR_HOME_P, IDR_ERA25_HOME_P);
      ReplacePicture(IDR_MENU_CHROME_BUTTON, IDR_ERA25_TOOLS);
      ReplacePicture(IDR_MENU_CHROME_BUTTON_H, IDR_ERA25_TOOLS_H);
      ReplacePicture(IDR_MENU_CHROME_BUTTON_P, IDR_ERA25_TOOLS_P);

      // The address bar.
      ReplacePicture(IDR_STAR, IDR_ERA25_STAR);
      ReplacePicture(IDR_STAR_H, IDR_ERA25_STAR);
      ReplacePicture(IDR_STAR_P, IDR_ERA25_STAR);
      ReplacePicture(IDR_STAR_D, IDR_ERA25_STAR);
      ReplacePicture(IDR_STARRED, IDR_ERA25_STAR_LIT);
      ReplacePicture(IDR_STARRED_H, IDR_ERA25_STAR_LIT);
      ReplacePicture(IDR_STARRED_P, IDR_ERA25_STAR_LIT);
      ReplacePicture(IDR_LOCK, IDR_ERA25_OMNIBOX_HTTPS_VALID);
      ReplacePicture(IDR_SECURITY_WARNING, IDR_ERA25_OMNIBOX_HTTPS_WARNING);
      ReplacePicture(IDR_LOCATIONBG_POPUPMODE_CENTER,
                     IDR_ERA25_OMNIBOX_POPUP_C);
      ReplacePicture(IDR_LOCATION_BAR_SELECTED_KEYWORD_BACKGROUND_L,
                     IDR_ERA25_KEYWORD_SEARCH_BUBBLE_LEFT);
      ReplacePicture(IDR_LOCATION_BAR_SELECTED_KEYWORD_BACKGROUND_C,
                     IDR_ERA25_KEYWORD_SEARCH_BUBBLE_CENTER);
      ReplacePicture(IDR_LOCATION_BAR_SELECTED_KEYWORD_BACKGROUND_R,
                     IDR_ERA25_KEYWORD_SEARCH_BUBBLE_RIGHT);

      // Tabs.
      ReplacePicture(IDR_TAB_ACTIVE_LEFT, IDR_ERA25_TAB_ACTIVE_LEFT);
      ReplacePicture(IDR_TAB_ACTIVE_CENTER, IDR_ERA25_TAB_ACTIVE_CENTER);
      ReplacePicture(IDR_TAB_ACTIVE_RIGHT, IDR_ERA25_TAB_ACTIVE_RIGHT);
      ReplacePicture(IDR_TAB_INACTIVE_LEFT, IDR_ERA25_TAB_INACTIVE_LEFT);
      ReplacePicture(IDR_TAB_INACTIVE_CENTER, IDR_ERA25_TAB_INACTIVE_CENTER);
      ReplacePicture(IDR_TAB_INACTIVE_RIGHT, IDR_ERA25_TAB_INACTIVE_RIGHT);
      ReplacePicture(IDR_TAB_ALPHA_LEFT, IDR_ERA25_TAB_ALPHA_LEFT);
      ReplacePicture(IDR_TAB_ALPHA_RIGHT, IDR_ERA25_TAB_ALPHA_RIGHT);
      ReplacePicture(IDR_TAB_CLOSE, IDR_ERA25_TAB_CLOSE);
      ReplacePicture(IDR_TAB_CLOSE_H, IDR_ERA25_TAB_CLOSE_H);
      ReplacePicture(IDR_TAB_CLOSE_P, IDR_ERA25_TAB_CLOSE_P);
      ReplacePicture(IDR_CLASSIC_EXTENSION_BUTTON_H,
                     IDR_ERA25_EXTENSION_BUTTON_H);
      ReplacePicture(IDR_CLASSIC_EXTENSION_BUTTON_P,
                     IDR_ERA25_EXTENSION_BUTTON_P);
      ReplacePicture(IDR_CLASSIC_EXTENSIONS_CHEVRON,
                     IDR_ERA25_EXTENSIONS_CHEVRON);
      ReplacePicture(IDR_CLASSIC_EXTENSIONS_CHEVRON_H,
                     IDR_ERA25_EXTENSIONS_CHEVRON_H);
      ReplacePicture(IDR_CLASSIC_EXTENSIONS_CHEVRON_P,
                     IDR_ERA25_EXTENSIONS_CHEVRON_P);

      // A crashed tab.
      ReplacePicture(IDR_CLASSIC_SAD_FAVICON, IDR_ERA25_SAD_FAVICON);
      ReplacePicture(IDR_NEWTAB_BUTTON, IDR_ERA25_NEWTAB);
      ReplacePicture(IDR_NEWTAB_BUTTON_H, IDR_ERA25_NEWTAB_H);
      ReplacePicture(IDR_TAB_CLOSE_MASK, IDR_ERA25_TAB_CLOSE_MASK);
      ReplacePicture(IDR_NEWTAB_BUTTON_MASK, IDR_ERA25_NEWTAB_MASK);
      ReplacePicture(IDR_NEWTAB_BUTTON_P, IDR_ERA25_NEWTAB_P);

      // The frame, the toolbar's background and the bookmark bar.
      ReplacePicture(IDR_THEME_FRAME, IDR_ERA25_THEME_FRAME);
      ReplacePicture(IDR_THEME_FRAME_INACTIVE, IDR_ERA25_THEME_FRAME_INACTIVE);
      ReplacePicture(IDR_THEME_FRAME_INCOGNITO,
                     IDR_ERA25_THEME_FRAME_INCOGNITO);
      ReplacePicture(IDR_THEME_FRAME_INCOGNITO_INACTIVE,
                     IDR_ERA25_THEME_FRAME_INCOGNITO_INACTIVE);
      ReplacePicture(IDR_THEME_TAB_BACKGROUND, IDR_ERA25_THEME_TAB_BACKGROUND);
      ReplacePicture(IDR_THEME_TAB_BACKGROUND_INACTIVE,
                     IDR_ERA25_THEME_TAB_BACKGROUND);
      ReplacePicture(IDR_THEME_TAB_BACKGROUND_INCOGNITO,
                     IDR_ERA25_THEME_TAB_BACKGROUND_INCOGNITO);
      ReplacePicture(IDR_THEME_TAB_BACKGROUND_INCOGNITO_INACTIVE,
                     IDR_ERA25_THEME_TAB_BACKGROUND_INCOGNITO);
      ReplacePicture(IDR_THEME_TAB_BACKGROUND_V,
                     IDR_ERA25_THEME_TAB_BACKGROUND_GLASS);
      ReplacePicture(IDR_THEME_TOOLBAR, IDR_ERA25_THEME_TOOLBAR_DEFAULT);
      ReplacePicture(IDR_CONTENT_TOP_LEFT_CORNER,
                     IDR_ERA25_CONTENT_TOP_LEFT_CORNER);
      ReplacePicture(IDR_CONTENT_TOP_CENTER, IDR_ERA25_CONTENT_TOP_CENTER);
      ReplacePicture(IDR_CONTENT_TOP_RIGHT_CORNER,
                     IDR_ERA25_CONTENT_TOP_RIGHT_CORNER);
      ReplacePicture(IDR_CLASSIC_BOOKMARK_BAR_FOLDER,
                     IDR_ERA25_BOOKMARK_BAR_FOLDER);
      ReplacePicture(IDR_CLASSIC_BOOKMARK_BAR_CHEVRONS, IDR_ERA25_CHEVRON);

      // The find bar and the incognito spy.
      ReplacePicture(IDR_FIND_DIALOG_LEFT, IDR_ERA25_FIND_DIALOG_LEFT);
      ReplacePicture(IDR_FIND_DIALOG_MIDDLE, IDR_ERA25_FIND_DIALOG_MIDDLE);
      ReplacePicture(IDR_FIND_DIALOG_RIGHT, IDR_ERA25_FIND_DIALOG_RIGHT);
      ReplacePicture(IDR_FIND_BOX_BACKGROUND, IDR_ERA25_FIND_BOX_BACKGROUND);
      ReplacePicture(IDR_FIND_BOX_BACKGROUND_LEFT,
                     IDR_ERA25_FIND_BOX_BACKGROUND_LEFT);
      ReplacePicture(IDR_FINDINPAGE_NEXT, IDR_ERA25_FINDINPAGE_NEXT);
      ReplacePicture(IDR_FINDINPAGE_NEXT_H, IDR_ERA25_FINDINPAGE_NEXT_H);
      ReplacePicture(IDR_FINDINPAGE_NEXT_P, IDR_ERA25_FINDINPAGE_NEXT_P);
      ReplacePicture(IDR_FINDINPAGE_PREV, IDR_ERA25_FINDINPAGE_PREV);
      ReplacePicture(IDR_FINDINPAGE_PREV_H, IDR_ERA25_FINDINPAGE_PREV_H);
      ReplacePicture(IDR_FINDINPAGE_PREV_P, IDR_ERA25_FINDINPAGE_PREV_P);
      ReplacePicture(IDR_OTR_ICON, IDR_ERA25_OTR_ICON);
      // Its close button is the one from the tabs.
      ReplacePicture(IDR_FINDINPAGE_CLOSE, IDR_ERA25_TAB_CLOSE);
      ReplacePicture(IDR_FINDINPAGE_CLOSE_H, IDR_ERA25_TAB_CLOSE_H);
      ReplacePicture(IDR_FINDINPAGE_CLOSE_P, IDR_ERA25_TAB_CLOSE_P);
      ReplacePicture(IDR_FINDINPAGE_CLOSE_MASK, IDR_ERA25_TAB_CLOSE_MASK);

      // The download shelf.
      ReplacePicture(IDR_DOWNLOAD_BUTTON_LEFT_TOP,
                     IDR_ERA25_DOWNLOAD_BUTTON_LEFT_TOP);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_LEFT_TOP_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_LEFT_TOP_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_LEFT_TOP_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_LEFT_TOP_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_LEFT_MIDDLE,
                     IDR_ERA25_DOWNLOAD_BUTTON_LEFT_MIDDLE);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_LEFT_MIDDLE_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_LEFT_MIDDLE_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_LEFT_MIDDLE_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_LEFT_MIDDLE_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_LEFT_BOTTOM,
                     IDR_ERA25_DOWNLOAD_BUTTON_LEFT_BOTTOM);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_LEFT_BOTTOM_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_LEFT_BOTTOM_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_LEFT_BOTTOM_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_LEFT_BOTTOM_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_CENTER_TOP,
                     IDR_ERA25_DOWNLOAD_BUTTON_CENTER_TOP);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_CENTER_TOP_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_CENTER_TOP_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_CENTER_TOP_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_CENTER_TOP_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_CENTER_MIDDLE,
                     IDR_ERA25_DOWNLOAD_BUTTON_CENTER_MIDDLE);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_CENTER_MIDDLE_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_CENTER_MIDDLE_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_CENTER_MIDDLE_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_CENTER_MIDDLE_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_CENTER_BOTTOM,
                     IDR_ERA25_DOWNLOAD_BUTTON_CENTER_BOTTOM);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_CENTER_BOTTOM_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_CENTER_BOTTOM_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_CENTER_BOTTOM_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_CENTER_BOTTOM_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_TOP,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_TOP);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_TOP_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_TOP_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_TOP_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_TOP_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_MIDDLE,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_MIDDLE);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_MIDDLE_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_MIDDLE_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_MIDDLE_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_MIDDLE_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_BOTTOM,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_BOTTOM);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_BOTTOM_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_BOTTOM_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_BOTTOM_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_BOTTOM_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_MENU_TOP,
                     IDR_ERA25_DOWNLOAD_BUTTON_MENU_TOP);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_MENU_TOP_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_MENU_TOP_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_MENU_TOP_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_MENU_TOP_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_MENU_MIDDLE,
                     IDR_ERA25_DOWNLOAD_BUTTON_MENU_MIDDLE);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_MENU_MIDDLE_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_MENU_MIDDLE_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_MENU_MIDDLE_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_MENU_MIDDLE_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_MENU_BOTTOM,
                     IDR_ERA25_DOWNLOAD_BUTTON_MENU_BOTTOM);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_MENU_BOTTOM_H,
                     IDR_ERA25_DOWNLOAD_BUTTON_MENU_BOTTOM_H);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_MENU_BOTTOM_P,
                     IDR_ERA25_DOWNLOAD_BUTTON_MENU_BOTTOM_P);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_TOP_NO_DD,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_TOP_NO_DD);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_MIDDLE_NO_DD,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_MIDDLE_NO_DD);
      ReplacePicture(IDR_DOWNLOAD_BUTTON_RIGHT_BOTTOM_NO_DD,
                     IDR_ERA25_DOWNLOAD_BUTTON_RIGHT_BOTTOM_NO_DD);
      ReplacePicture(IDR_CLASSIC_HISTORY, IDR_ERA25_HISTORY);
      ReplacePicture(IDR_DOWNLOADS_FAVICON, IDR_ERA25_DOWNLOADS_FAVICON);
      ReplacePicture(IDR_PLUGINS_FAVICON, IDR_ERA25_PLUGINS_FAVICON);
      ReplacePicture(IDR_CLASSIC_BUBBLE_ARROW_BOTTOM,
                     IDR_ERA25_BUBBLE_ARROW_BOTTOM);
      ReplacePicture(IDR_CLASSIC_BUBBLE_ARROW_LEFT,
                     IDR_ERA25_BUBBLE_ARROW_LEFT);
      ReplacePicture(IDR_CLASSIC_BUBBLE_ARROW_RIGHT,
                     IDR_ERA25_BUBBLE_ARROW_RIGHT);
      ReplacePicture(IDR_CLASSIC_BUBBLE_ARROW_TOP, IDR_ERA25_BUBBLE_ARROW_TOP);
      ReplacePicture(IDR_CLASSIC_BUBBLE_BOTTOM, IDR_ERA25_BUBBLE_BOTTOM);
      ReplacePicture(IDR_CLASSIC_BUBBLE_BOTTOM_LEFT,
                     IDR_ERA25_BUBBLE_BOTTOM_LEFT);
      ReplacePicture(IDR_CLASSIC_BUBBLE_BOTTOM_RIGHT,
                     IDR_ERA25_BUBBLE_BOTTOM_RIGHT);
      ReplacePicture(IDR_CLASSIC_BUBBLE_LEFT, IDR_ERA25_BUBBLE_LEFT);
      ReplacePicture(IDR_CLASSIC_BUBBLE_RIGHT, IDR_ERA25_BUBBLE_RIGHT);
      ReplacePicture(IDR_CLASSIC_BUBBLE_TOP, IDR_ERA25_BUBBLE_TOP);
      ReplacePicture(IDR_CLASSIC_BUBBLE_TOP_LEFT, IDR_ERA25_BUBBLE_TOP_LEFT);
      ReplacePicture(IDR_CLASSIC_BUBBLE_TOP_RIGHT, IDR_ERA25_BUBBLE_TOP_RIGHT);
      ReplacePicture(IDR_CLASSIC_DEFAULT_FAVICON, IDR_ERA25_DEFAULT_FAVICON);
      ReplacePicture(IDR_PAGEINFO_GOOD, IDR_ERA25_PAGEINFO_GOOD);
      ReplacePicture(IDR_PAGEINFO_BAD, IDR_ERA25_PAGEINFO_BAD);
      ReplacePicture(IDR_DOWNLOAD_MALICIOUS, IDR_ERA25_DOWNLOAD_MALICIOUS);
      ReplacePicture(IDR_INFOBAR_ALT_NAV_URL, IDR_ERA25_INFOBAR_ALT_NAV_URL);
      ReplacePicture(IDR_INFOBAR_RESTORE_SESSION,
                     IDR_ERA25_INFOBAR_RESTORE_SESSION);
      ReplacePicture(IDR_INFOBAR_THEME, IDR_ERA25_INFOBAR_THEME);
      ReplacePicture(IDR_INFOBAR_GEOLOCATION, IDR_ERA25_INFOBAR_GEOLOCATION);
      ReplacePicture(IDR_INFOBAR_SAVEPASSWORD, IDR_ERA25_INFOBAR_SAVEPASSWORD);
      ReplacePicture(IDR_INFOBAR_QUESTIONMARK, IDR_ERA25_INFOBAR_QUESTIONMARK);
      ReplacePicture(IDR_CLASSIC_BLOCKED_COOKIES, IDR_ERA25_BLOCKED_COOKIES);
      ReplacePicture(IDR_CLASSIC_BLOCKED_IMAGES, IDR_ERA25_BLOCKED_IMAGES);
      ReplacePicture(IDR_CLASSIC_BLOCKED_LOCATION, IDR_ERA25_BLOCKED_LOCATION);
      ReplacePicture(IDR_CLASSIC_BLOCKED_POPUPS, IDR_ERA25_BLOCKED_POPUPS);
      ReplacePicture(IDR_CLASSIC_BLOCKED_SCRIPT, IDR_ERA25_BLOCKED_SCRIPT);
      ReplacePicture(IDR_CLOSE_BAR_MASK, IDR_ERA25_CLOSE_BAR_MASK);

      // The incognito new tab page. Not a picture, but swapped the same way.
      ReplacePicture(IDR_CLASSIC_INCOGNITO_TAB_HTML,
                     IDR_ERA25_INCOGNITO_TAB_HTML);
      // The same for the error pages, see components/classic_error_pages/.
      ReplacePicture(IDR_CLASSIC_SSL_ERROR_HTML, IDR_ERA25_SSL_ERROR_HTML);
      ReplacePicture(IDR_CLASSIC_MALWARE_HTML, IDR_ERA25_MALWARE_HTML);
      ReplacePicture(IDR_CLASSIC_NET_ERROR_HTML, IDR_ERA25_NET_ERROR_HTML);
      // And the player for sound and video in pages.
      ReplacePicture(IDR_CLASSIC_PLAYER_CSS, IDR_ERA25_PLAYER_CSS);
      ReplacePicture(IDR_CLASSIC_CONTROLS_CSS, IDR_ERA25_CONTROLS_CSS);
      if (era.built_in == Era::kChrome47 || era.built_in == Era::kChrome66) {
        // Chrome 37 and newer had one page for all warnings.
        ReplacePicture(IDR_CLASSIC_SSL_ERROR_HTML, IDR_ERA66_SSL_ERROR_HTML);
        ReplacePicture(IDR_CLASSIC_MALWARE_HTML, IDR_ERA66_SSL_ERROR_HTML);
        ReplacePicture(IDR_CLASSIC_NET_ERROR_HTML, IDR_ERA66_NET_ERROR_HTML);
      }
      if (era.built_in == Era::kChrome47) {
        AddPictures47(era);
      }
      if (era.built_in == Era::kChrome66) {
        AddPictures66(era);
      }
      break;
  }
}

}  // namespace

void RegisterEraPictures() {
  SetTexts();
  UseEra(LoadEraWithPictures());
  ShowEraProblems(CurrentEra().problems);
}

std::unique_ptr<EraData> LoadEraWithPictures() {
  std::unique_ptr<EraData> era = LoadEra();
  AddLogos(*era);
  AddBuiltInPictures(*era);
  LoadPictureFiles(*era);
  FindTexts(*era);

  // These pages are in the list of pictures, and can be another era's.
  constexpr std::pair<const char*, int> kPages[] = {
      {kIncognitoPage, IDR_CLASSIC_INCOGNITO_TAB_HTML},
      {"ssl-error", IDR_CLASSIC_SSL_ERROR_HTML},
      {"malware", IDR_CLASSIC_MALWARE_HTML},
      {"net-error", IDR_CLASSIC_NET_ERROR_HTML}};
  for (const auto& [page, id] : kPages) {
    const auto it = era->page_eras.find(page);
    if (it == era->page_eras.end()) {
      continue;
    }
    EraData& from = *it->second;
    if (from.pictures.empty()) {
      AddBuiltInPictures(from);
    }
    era->pictures.erase(id);
    if (const auto theirs = from.pictures.find(id);
        theirs != from.pictures.end()) {
      era->pictures.insert(*theirs);
    }
  }
  return era;
}

void ShowEraProblems(const std::vector<std::string>& problems) {
#if BUILDFLAG(IS_WIN)
  std::string text;
  for (const std::string& problem : problems) {
    text += problem + "\n\n";
  }
  if (!text.empty()) {
    ::MessageBoxW(nullptr, base::UTF8ToWide(text).c_str(),
                  L"Something is wrong in the classic folder",
                  MB_OK | MB_ICONWARNING);
  }
#endif
}

}  // namespace classic
