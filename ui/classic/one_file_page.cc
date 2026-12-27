// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/classic/one_file_page.h"

#include <map>
#include <string_view>
#include <vector>

#include "base/base64.h"
#include "base/files/file_enumerator.h"
#include "base/files/file_util.h"
#include "base/strings/strcat.h"
#include "base/strings/string_util.h"
#include "ui/classic/brand.h"

namespace classic {

namespace {

std::string MimeType(const base::FilePath& file) {
  static constexpr struct {
    const char* extension;
    const char* type;
  } kTypes[] = {
      {".png", "image/png"},   {".gif", "image/gif"},
      {".jpg", "image/jpeg"},  {".jpeg", "image/jpeg"},
      {".webp", "image/webp"}, {".svg", "image/svg+xml"},
      {".ico", "image/x-icon"}, {".mp3", "audio/mpeg"},
      {".woff2", "font/woff2"}, {".ttf", "font/ttf"},
  };
  for (const auto& [extension, type] : kTypes) {
    if (file.MatchesExtension(
            base::FilePath::FromASCII(extension).value())) {
      return type;
    }
  }
  return "application/octet-stream";
}

// <script src="x.js"></script> becomes <script>...</script>, and
// <link rel="stylesheet" href="x.css"> becomes <style>...</style>.
void PutIn(std::string& html,
           const std::string& name,
           std::string_view tag,
           std::string_view attribute,
           std::string_view replacement_tag,
           const std::string& text) {
  size_t from = 0;
  while (true) {
    size_t at = std::string::npos;
    size_t length = 0;
    for (const char* quote : {"\"", "'"}) {
      const std::string link =
          base::StrCat({" ", attribute, "=", quote, name, quote});
      at = html.find(link, from);
      length = link.size();
      if (at != std::string::npos) {
        break;
      }
    }
    if (at == std::string::npos) {
      return;
    }
    const size_t start = html.rfind('<', at);
    size_t end = html.find('>', at);
    if (start == std::string::npos || end == std::string::npos ||
        html.compare(start + 1, tag.size(), tag) != 0) {
      from = at + length;
      continue;
    }
    // Keep things like type="module".
    const std::string others =
        tag == replacement_tag
            ? base::StrCat({html.substr(start + 1 + tag.size(),
                                        at - start - 1 - tag.size()),
                            html.substr(at + length, end - at - length)})
            : std::string();
    ++end;
    const std::string close = base::StrCat({"</", tag, ">"});
    if (html.compare(end, close.size(), close) == 0) {
      end += close.size();
    }
    const std::string whole =
        base::StrCat({"<", replacement_tag, others, ">", text, "</",
                      replacement_tag, ">"});
    html.replace(start, end - start, whole);
    from = start + whole.size();
  }
}

}  // namespace

namespace {

// Every link to one of the files becomes the file itself.
void PutInPictures(const std::map<std::string, std::string>& data_urls,
                   std::string& text) {
  for (const auto& [name, url] : data_urls) {
    for (const auto& [before, after] :
         std::vector<std::pair<std::string, std::string>>{
             {"\"", "\""}, {"'", "'"}, {"(", ")"}}) {
      base::ReplaceSubstringsAfterOffset(&text, 0,
                                         base::StrCat({before, name, after}),
                                         base::StrCat({before, url, after}));
    }
  }
}

}  // namespace

std::string OneFileStyle(const base::FilePath& folder,
                         const std::string& name) {
  std::string css;
  if (!base::ReadFileToString(folder.AppendASCII(name), &css)) {
    return std::string();
  }
  std::map<std::string, std::string> data_urls;
  base::FileEnumerator files(folder, /*recursive=*/false,
                             base::FileEnumerator::FILES);
  for (base::FilePath file = files.Next(); !file.empty(); file = files.Next()) {
    std::string contents;
    if (!file.MatchesExtension(FILE_PATH_LITERAL(".css")) &&
        !IsFileOfBrand(file) &&
        base::ReadFileToString(FileForBrand(file), &contents)) {
      data_urls[file.BaseName().AsUTF8Unsafe()] = base::StrCat(
          {"data:", MimeType(file), ";base64,", base::Base64Encode(contents)});
    }
  }
  PutInPictures(data_urls, css);
  return css;
}

std::string OneFilePage(const base::FilePath& folder) {
  std::string html;
  std::map<std::string, std::string> scripts;
  std::map<std::string, std::string> styles;
  std::map<std::string, std::string> data_urls;

  base::FileEnumerator files(folder, /*recursive=*/true,
                             base::FileEnumerator::FILES);
  for (base::FilePath file = files.Next(); !file.empty(); file = files.Next()) {
    std::string contents;
    base::FilePath path;
    if (IsFileOfBrand(file) ||
        !base::ReadFileToString(FileForBrand(file), &contents) ||
        !folder.AppendRelativePath(file, &path)) {
      continue;
    }
    std::string name = path.AsUTF8Unsafe();
    base::ReplaceChars(name, "\\", "/", &name);
    if (name == "index.html") {
      html = std::move(contents);
    } else if (file.MatchesExtension(FILE_PATH_LITERAL(".js"))) {
      scripts[name] = std::move(contents);
    } else if (file.MatchesExtension(FILE_PATH_LITERAL(".css"))) {
      styles[name] = std::move(contents);
    } else {
      data_urls[name] = base::StrCat({"data:", MimeType(file), ";base64,",
                                      base::Base64Encode(contents)});
    }
  }

  PutInPictures(data_urls, html);
  for (auto& [name, text] : styles) {
    PutInPictures(data_urls, text);
    PutIn(html, name, "link", "href", "style", text);
  }
  for (auto& [name, text] : scripts) {
    PutInPictures(data_urls, text);
    // This would end the script right there.
    base::ReplaceSubstringsAfterOffset(&text, 0, "</script", "<\\/script");
    PutIn(html, name, "script", "src", "script", text);
  }
  return PutBrandInPage(std::move(html));
}

}  // namespace classic
