// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/classic_theme/classic_theme_css.h"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>

#include "base/numerics/safe_conversions.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/themes/theme_properties.h"
#include "chrome/browser/themes/theme_service.h"
#include "chrome/browser/themes/theme_service_factory.h"
#include "chrome/common/extensions/manifest_handlers/theme_handler.h"
#include "chrome/grit/theme_resources.h"
#include "components/bookmarks/common/bookmark_pref_names.h"
#include "components/prefs/pref_service.h"
#include "extensions/browser/extension_registry.h"
#include "extensions/common/extension.h"
#include "ui/base/theme_provider.h"

namespace classic {

namespace {

using TP = ThemeProperties;

// Chrome 5: BookmarkBarView::kNewtabBarHeight. The bar floats over the top of
// the page and shows that part of the picture itself, see
// classic_bookmark_bar_parts.cc.
constexpr int kNewTabBarHeight = 57;

// [r, g, b] or [r, g, b, opacity] in the manifest.
std::optional<std::string> ColorToCss(const base::Value& value) {
  const base::ListValue* const parts = value.GetIfList();
  if (!parts || (parts->size() != 3 && parts->size() != 4)) {
    return std::nullopt;
  }
  std::string css = "rgb(";
  for (size_t i = 0; i < 3; ++i) {
    const std::optional<double> part = (*parts)[i].GetIfDouble();
    if (!part) {
      return std::nullopt;
    }
    base::StrAppend(
        &css,
        {base::NumberToString(std::clamp(base::ClampRound(*part), 0, 255)),
         " "});
  }
  const double opacity =
      parts->size() == 4 ? (*parts)[3].GetIfDouble().value_or(1) : 1;
  return base::StrCat(
      {css, "/ ", base::NumberToString(std::clamp(opacity, 0.0, 1.0)), ")"});
}

// ntp_text -> ntp-text. Nothing if it can't be part of a name in CSS.
std::optional<std::string> NameToCss(std::string_view name) {
  if (!std::ranges::all_of(name, [](char c) {
        return base::IsAsciiAlphaNumeric(c) || c == '_';
      })) {
    return std::nullopt;
  }
  std::string css = base::ToLowerASCII(name);
  base::ReplaceChars(css, "_", "-", &css);
  return css;
}

}  // namespace

std::string GetThemeCss(Profile* profile) {
  profile = profile->GetOriginalProfile();
  std::string css = ":root {\n";
  auto add = [&css](std::string_view name, std::string_view value) {
    base::StrAppend(&css, {"  --theme-", name, ": ", value, ";\n"});
  };

  ThemeService* const service = ThemeServiceFactory::GetForProfile(profile);
  const std::string id = service->GetThemeID();
  const extensions::Extension* const extension =
      extensions::ExtensionRegistry::Get(profile)->enabled_extensions().GetByID(
          id);
  const base::DictValue* const colors =
      extension && extension->is_theme()
          ? extensions::ThemeInfo::GetColors(extension)
          : nullptr;
  if (colors) {
    for (const auto [name, value] : *colors) {
      const std::optional<std::string> css_name = NameToCss(name);
      const std::optional<std::string> color = ColorToCss(value);
      if (css_name && color) {
        add(*css_name, *color);
      }
    }
  }

  const ui::ThemeProvider& theme =
      ThemeService::GetThemeProviderForProfile(profile);
  const int alignment = theme.GetDisplayProperty(TP::NTP_BACKGROUND_ALIGNMENT);
  if (theme.HasCustomImage(IDR_THEME_NTP_BACKGROUND)) {
    add("ntp-background-image",
        base::StrCat(
            {"url(chrome://theme/IDR_THEME_NTP_BACKGROUND?", id, ")"}));
    add("ntp-background-repeat", TP::TilingToString(theme.GetDisplayProperty(
                                     TP::NTP_BACKGROUND_TILING)));
    std::string position = TP::AlignmentToString(alignment);
    if ((alignment & TP::ALIGN_TOP) &&
        !profile->GetPrefs()->GetBoolean(bookmarks::prefs::kShowBookmarkBar)) {
      // "right top" -> "right -57px"
      position = base::StrCat({position.substr(0, position.find(' ')), " -",
                               base::NumberToString(kNewTabBarHeight), "px"});
    }
    add("ntp-background-position", position);
  }
  if (theme.HasCustomImage(IDR_THEME_NTP_ATTRIBUTION)) {
    add("ntp-attribution-display", "block");
    // Chrome 25: on the left if the theme's picture is on the right.
    const bool left = alignment & TP::ALIGN_RIGHT;
    add("ntp-attribution-left", left ? "0" : "auto");
    add("ntp-attribution-right", left ? "auto" : "0");
    add("ntp-attribution-align", left ? "right" : "left");
  }
  return css + "}\n";
}

}  // namespace classic
