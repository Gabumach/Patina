// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/classic/translations.h"

#include <optional>
#include <vector>

#include "base/containers/adapters.h"
#include "base/files/file_util.h"
#include "base/i18n/rtl.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/strings/strcat.h"
#include "base/strings/string_util.h"
#include "base/strings/stringprintf.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "ui/classic/brand.h"
#include "ui/classic/era_files.h"

namespace classic {

namespace {

// `classicTexts` is in front of this.
constexpr std::string_view kScript = R"(
function T(text) {
  return Object.prototype.hasOwnProperty.call(classicTexts, text) ?
      classicTexts[text] : text;
}
T.all = function(list) {
  for (var key in list) {
    if (typeof list[key] == 'string')
      list[key] = T(list[key]);
    else if (list[key] && typeof list[key] == 'object')
      T.all(list[key]);
  }
  return list;
};
// Arabic, Farsi, Hebrew and Urdu have this.
if (T('ltr') == 'rtl')
  document.documentElement.dir = 'rtl';
T.page = function(root) {
  var walker = document.createTreeWalker(root, NodeFilter.SHOW_ALL);
  for (var node = root; node; node = walker.nextNode()) {
    if (node.nodeType == Node.TEXT_NODE) {
      var english = node.data.trim();
      if (english && !/^(SCRIPT|STYLE)$/.test(node.parentNode.nodeName)) {
        var text = T(english.replace(/\s+/g, ' '));
        if (text != english)
          node.data = node.data.replace(english, function() { return text; });
      }
    } else if (node.nodeType == Node.ELEMENT_NODE) {
      ['title', 'placeholder', 'label', 'aria-label', 'value'].forEach(
          function(name) {
        // Only the values that you see.
        if (node.hasAttribute(name) &&
            (name != 'value' || /^(button|submit|reset)$/.test(node.type))) {
          node.setAttribute(name, T(node.getAttribute(name)));
        }
      });
    }
  }
};
)";

void ReadFile(const base::FilePath& path, EraData& era) {
  std::string text;
  if (!base::ReadFileToString(path, &text)) {
    return;
  }
  auto json = base::JSONReader::ReadAndReturnValueWithError(
      text,
      base::JSON_PARSE_CHROMIUM_EXTENSIONS | base::JSON_ALLOW_TRAILING_COMMAS);
  if (!json.has_value() || !json->is_dict()) {
    era.problems.push_back(
        path.AsUTF8Unsafe() + ": " +
        (json.has_value() ? "has to start with {" : json.error().ToString()));
    return;
  }
  for (const auto [english, translation] : json->GetDict()) {
    if (!translation.is_string()) {
      era.problems.push_back(path.AsUTF8Unsafe() + ": the text for \"" +
                             english + "\" has to be in quotes");
    } else if (english.starts_with("IDS_")) {
      era.named_texts[english] = base::UTF8ToUTF16(translation.GetString());
    } else {
      era.page_texts[english] = translation.GetString();
    }
  }
}

}  // namespace

void LoadTranslations(const base::FilePath& classic_folder, EraData& era) {
  std::vector<base::FilePath> folders = {classic_folder};
  // The era we're based on first, so that ours replaces its texts.
  for (const base::FilePath& folder : base::Reversed(era.folders)) {
    folders.push_back(folder);
  }
  const std::string file =
      base::StrCat({base::i18n::GetConfiguredLocale(), ".json"});
  for (const base::FilePath& folder : folders) {
    ReadFile(folder.AppendASCII("translations").AppendASCII(file), era);
  }
}

const std::u16string* TextForEra(int resource_id) {
  const EraData* const era = CurrentEraIfAny();
  if (!era) {
    return nullptr;
  }
  const auto it = era->texts.find(resource_id);
  return it == era->texts.end() ? nullptr : &it->second;
}

std::string TranslatePageText(std::string_view english, const EraData* era) {
  const auto& texts = (era ? *era : CurrentEra()).page_texts;
  const auto it = texts.find(std::string(english));
  return it == texts.end() ? std::string(english) : it->second;
}

std::string TranslateHtml(std::string_view html, const EraData* era) {
  constexpr std::string_view kStart = "<!--translate-->";
  constexpr std::string_view kEnd = "<!--/translate-->";
  std::string result;
  while (true) {
    const size_t start = html.find(kStart);
    const size_t end = start == std::string_view::npos
                           ? std::string_view::npos
                           : html.find(kEnd, start);
    if (end == std::string_view::npos) {
      result += html;
      return result;
    }
    result += html.substr(0, start);
    result += TranslatePageText(
        base::CollapseWhitespaceASCII(
            html.substr(start + kStart.size(), end - start - kStart.size()),
            /*trim_sequences_with_line_breaks=*/false),
        era);
    html.remove_prefix(end + kEnd.size());
  }
}

std::string TranslationsScript(const EraData* era) {
  base::DictValue texts;
  for (const auto& [english, translation] :
       (era ? *era : CurrentEra()).page_texts) {
    texts.Set(english, translation);
  }
  // It writes < as \u003C, so nothing in there can end the script. We do the
  // same for the rest that isn't ASCII, because some of the old pages don't say
  // that they're UTF-8, and for $: in an error page, Chromium would fill in a
  // $i18n{...}, and crash if it doesn't know it.
  std::string script = "var classicTexts = ";
  for (const char16_t c : base::UTF8ToUTF16(
           PutBrandInPage(base::WriteJson(texts).value_or("{}")))) {
    if (c < 0x80 && c != '$') {
      script += static_cast<char>(c);
    } else {
      base::StringAppendF(&script, "\\u%04X", static_cast<unsigned>(c));
    }
  }
  return base::StrCat({script, ";", kScript});
}

}  // namespace classic
