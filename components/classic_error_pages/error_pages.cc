// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "components/classic_error_pages/error_pages.h"

#include "base/strings/strcat.h"
#include "base/strings/string_util.h"
#include "components/grit/components_resources.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/brand.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_files.h"
#include "ui/classic/translations.h"

namespace classic {

namespace {

// Chrome 5's. Another era's is swapped in by PictureForEra(), like a picture.
int BuiltInPage(std::string_view name) {
  if (name == "malware") {
    return IDR_CLASSIC_MALWARE_HTML;
  }
  if (name == "net-error") {
    return IDR_CLASSIC_NET_ERROR_HTML;
  }
  return IDR_CLASSIC_SSL_ERROR_HTML;
}

void SetBrandKeys(base::DictValue& data) {
  data.Set(kProductKey, LongName());
  data.Set(kBrandKey, GetOwnBrand()                  ? ""
                      : GetBrand() == Brand::kChrome ? "chrome"
                                                     : "chromium");
}

}  // namespace

std::string ErrorPage(std::string_view name) {
  const auto& resources = ui::ResourceBundle::GetSharedInstance();
  std::string html;
  if (const std::string* const file = ErrorPageFile(std::string(name))) {
    html = *file;
    // 156 fills in $i18n{...}, and crashes if it doesn't know one.
    base::ReplaceSubstringsAfterOffset(&html, 0, "$i18n", "$ i18n");
  } else {
    html = resources.LoadDataResourceString(PictureForEra(BuiltInPage(name)));
  }
  if (html.empty()) {
    return html;
  }

  // Our script goes before all others, but after <!DOCTYPE html>: without that
  // in front, a page is laid out like in the nineties.
  const std::string lower = base::ToLowerASCII(html);
  size_t start = lower.find("<head>");
  if (start != std::string::npos) {
    start += std::string_view("<head>").size();
  } else {
    start = lower.starts_with("<!doctype") ? lower.find('>') + 1 : 0;
  }
  html.insert(
      start,
      base::StrCat({"<script>",
                    TranslationsScript(&EraForPage(std::string(name))),
                    resources.LoadDataResourceString(IDR_CLASSIC_ERROR_PAGE_JS),
                    "</script>"}));
  return html;
}

std::string WarningPage(const std::u16string& host, base::DictValue& data) {
  const std::string* const type = data.FindString("type");
  const bool malware = type && *type == "SAFEBROWSING" &&
                       !data.FindBool("billing").value_or(false);
  data.Set("classicHost", host);
  SetBrandKeys(data);
  return ErrorPage(malware ? "malware" : "ssl-error");
}

base::DictValue NetErrorPageParams() {
  base::DictValue params;
  std::string page = ErrorPage("net-error");
  if (!page.empty()) {
    params.Set(kNetErrorPageKey, std::move(page));
    SetBrandKeys(params);
  }
  return params;
}

}  // namespace classic
