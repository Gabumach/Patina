// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/classic/brand.h"

#include <algorithm>
#include <atomic>

#include "base/containers/span.h"
#include "base/files/file_util.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "ui/classic/look.h"
#include "ui/classic/translations.h"

namespace classic {

namespace {

constexpr std::u16string_view kChromium = u"Chromium";
constexpr std::u16string_view kChrome = u"Chrome";
constexpr std::u16string_view kGoogleChrome = u"Google Chrome";
// Only in texts of ours.
constexpr std::u16string_view kGoogleChromium = u"Google Chromium";

// "The Chromium Authors" made it, and "the Chromium open source project" is
// what Chrome is made from: these stay.
constexpr std::u16string_view kKeepChromium[] = {
    u" Authors", u" open source", u" project", u" Project", u"</a>"};
// Things that are only called Chrome.
constexpr std::u16string_view kKeepChrome[] = {
    u" Web Store", u" Enterprise", u" OS",        u" Root", u" Remote",
    u" App",       u" app",        u" Education", u"/"};

// Set by LoadEra(). The other processes have no era, only the switch.
constexpr int kNotSet = -1;
std::atomic<int> g_brand = kNotSet;

// Written once, before there are any windows.
std::atomic<const int*> g_long_name = nullptr;
base::span<const int> g_long_name_texts;
base::span<const int> g_never_texts;

bool StartsWithAny(std::u16string_view text,
                   base::span<const std::u16string_view> list) {
  return std::ranges::any_of(
      list, [&](std::u16string_view start) { return text.starts_with(start); });
}

void ReplaceName(std::u16string& text,
                 std::u16string_view from,
                 std::u16string_view to,
                 base::span<const std::u16string_view> keep,
                 bool whole_word) {
  size_t at = 0;
  while ((at = text.find(from, at)) != std::u16string::npos) {
    const std::u16string_view before = std::u16string_view(text).substr(0, at);
    const std::u16string_view after =
        std::u16string_view(text).substr(at + from.size());
    const bool part_of_word =
        whole_word &&
        ((!after.empty() && base::IsAsciiAlphaNumeric(after[0])) ||
         (!before.empty() && base::IsAsciiAlphaNumeric(before.back())) ||
         before.ends_with(u"Google "));
    if (part_of_word || StartsWithAny(after, keep)) {
      at += from.size();
      continue;
    }
    text.replace(at, from.size(), to);
    at += to.size();
  }
}

std::string_view BrandFileName() {
  return GetBrand() == Brand::kChrome ? "chrome" : "chromium";
}

}  // namespace

bool ParseBrand(std::string_view name, Brand& brand) {
  if (name == "chrome") {
    brand = Brand::kChrome;
    return true;
  }
  if (name == "chromium") {
    brand = Brand::kChromium;
    return true;
  }
  return false;
}

Brand GetBrand() {
  const int brand = g_brand;
  if (brand != kNotSet) {
    return static_cast<Brand>(brand);
  }
  Brand from_switch = Brand::kChromium;
  ParseBrand(GetLook().brand, from_switch);
  return from_switch;
}

void SetBrand(Brand brand) {
  g_brand = static_cast<int>(brand);
}

std::u16string_view LongName() {
  return GetBrand() == Brand::kChrome ? kGoogleChrome : kChromium;
}

std::u16string_view ShortName() {
  return GetBrand() == Brand::kChrome ? kChrome : kChromium;
}

void SetBrandTexts(base::span<const int> long_name,
                   base::span<const int> never) {
  g_long_name_texts = long_name;
  g_never_texts = never;
  g_long_name = long_name.data();
}

std::u16string PutBrandInText(int resource_id, std::u16string text) {
  if (const std::u16string* const translation = TextForEra(resource_id)) {
    text = *translation;
  }
  if (text.find(u"Chrom") == std::u16string::npos) {
    return text;
  }
  const bool has_lists = g_long_name.load() != nullptr;
  if (has_lists && std::ranges::binary_search(g_never_texts, resource_id)) {
    return text;
  }
  ReplaceName(text, kGoogleChromium, LongName(), {}, /*whole_word=*/false);
  if (GetBrand() == Brand::kChrome) {
    const bool long_name =
        has_lists && std::ranges::binary_search(g_long_name_texts, resource_id);
    ReplaceName(text, kChromium, long_name ? kGoogleChrome : kChrome,
                kKeepChromium, /*whole_word=*/false);
  } else {
    // Some of 156's texts say Chrome in Chromium too.
    ReplaceName(text, u"Google Chrome help", u"Chromium help", {},
                /*whole_word=*/false);
    ReplaceName(text, kChrome, kChromium, kKeepChrome, /*whole_word=*/true);
  }
  return text;
}

std::string PutBrandInPage(std::string text) {
  base::ReplaceSubstringsAfterOffset(&text, 0, "$brand{long}",
                                     base::UTF16ToUTF8(LongName()));
  base::ReplaceSubstringsAfterOffset(&text, 0, "$brand{short}",
                                     base::UTF16ToUTF8(ShortName()));
  return text;
}

base::FilePath FileForBrand(const base::FilePath& file) {
  const base::FilePath branded =
      file.InsertBeforeExtensionASCII(std::string(".").append(BrandFileName()));
  return base::PathExists(branded) ? branded : file;
}

bool IsFileOfBrand(const base::FilePath& file) {
  const std::string name =
      base::ToLowerASCII(file.BaseName().RemoveExtension().AsUTF8Unsafe());
  return name.ends_with(".chrome") || name.ends_with(".chromium");
}

}  // namespace classic
