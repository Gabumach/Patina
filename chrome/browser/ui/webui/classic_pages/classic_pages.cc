// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/classic_pages/classic_pages.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/ref_counted_memory.h"
#include "base/no_destructor.h"
#include "base/strings/escape.h"
#include "base/strings/strcat.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/thread_pool.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/webui/classic_pages/classic_eras.h"
#include "chrome/browser/ui/webui/classic_pages/classic_memory.h"
#include "chrome/browser/ui/webui/classic_pages/classic_settings.h"
#include "chrome/browser/ui/webui/favicon_source.h"
#include "chrome/browser/ui/webui/fileicon_source.h"
#include "chrome/browser/ui/webui/theme_source.h"
#include "chrome/common/webui_url_constants.h"
#include "components/favicon_base/favicon_url_parser.h"
#include "content/public/browser/url_data_source.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_controller.h"
#include "content/public/browser/web_ui_data_source.h"
#include "content/public/browser/web_ui_message_handler.h"
#include "content/public/browser/webui_config.h"
#include "content/public/browser/webui_config_map.h"
#include "content/public/common/bindings_policy.h"
#include "content/public/common/url_constants.h"
#include "printing/buildflags/buildflags.h"
#include "services/network/public/mojom/content_security_policy.mojom.h"
#include "ui/classic/brand.h"
#include "ui/classic/era_files.h"
#include "ui/classic/translations.h"
#include "url/gurl.h"

#if BUILDFLAG(ENABLE_PRINT_PREVIEW)
#include "chrome/browser/ui/webui/print_preview/print_preview_ui.h"
#endif

namespace classic {

namespace {

// Reads one file of a page. Runs on a background thread, every time the page
// asks: after a change, reloading the page is enough. `era` is the page's, not
// always the one in use. Eras stay in memory.
scoped_refptr<base::RefCountedMemory> ReadPageFile(const EraData* era,
                                                   const base::FilePath& folder,
                                                   const std::string& request) {
  std::string path = request.substr(0, request.find_first_of("?#"));
  path = base::UnescapeBinaryURLComponent(path);
  // chrome://history and also chrome://history/something: the page itself.
  const size_t name =
      path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1;
  if (path.find('.', name) == std::string::npos) {
    path = "index.html";
  }

  // Not a file, see ui/classic/translations.h.
  if (path == "shared/translations.js") {
    return base::MakeRefCounted<base::RefCountedString>(
        TranslationsScript(era));
  }

  // The pictures of the eras in chrome://eras: the era's own, or else the one
  // that comes with the page.
  if (folder.BaseName().MaybeAsASCII() == "eras") {
    std::string png;
    const base::FilePath preview = EraPreviewFile(path);
    if (!preview.empty() && base::ReadFileToString(preview, &png)) {
      return base::MakeRefCounted<base::RefCountedString>(std::move(png));
    }
  }

  // What several pages of an era use: classic/eras/<era>/shared/, next to
  // pages/.
  base::FilePath root = folder;
  constexpr std::string_view kShared = "shared/";
  const bool is_shared = path.starts_with(kShared);
  const base::FilePath page_name = folder.BaseName();
  if (is_shared) {
    path.erase(0, kShared.size());
    root = folder.DirName().DirName().AppendASCII("shared");
  }

  const base::FilePath relative =
      base::FilePath::FromUTF8Unsafe(path).NormalizePathSeparators();
  std::string content;
  const auto read = [&](const base::FilePath& from) {
    // The logo of this brand, see ui/classic/brand.h.
    return base::ReadFileToString(FileForBrand(from.Append(relative)),
                                  &content);
  };
  // What isn't there can come from an era below, like its other pages.
  const auto read_below = [&] {
    std::vector<base::FilePath> eras = era->folders;
    eras.push_back(ErasFolder().AppendASCII("5"));
    return std::ranges::any_of(eras, [&](const base::FilePath& from) {
      return read(is_shared ? from.AppendASCII("shared")
                            : from.AppendASCII("pages").Append(page_name));
    });
  };
  // Only files inside these two folders.
  if (relative.IsAbsolute() || relative.ReferencesParent() ||
      path.find(':') != std::string::npos || (!read(root) && !read_below())) {
    LOG(ERROR) << "Classic: no file " << path << " in " << root;
    return nullptr;  // "Not found" to the page.
  }
  if (relative.MatchesExtension(FILE_PATH_LITERAL(".html")) ||
      relative.MatchesExtension(FILE_PATH_LITERAL(".js")) ||
      relative.MatchesExtension(FILE_PATH_LITERAL(".css"))) {
    content = PutBrandInPage(std::move(content));
    // For the list of eras in the settings.
    base::ReplaceSubstringsAfterOffset(
        &content, 0, "$era{all}", base::JoinString(CurrentEra().all_eras, ","));
    base::ReplaceSubstringsAfterOffset(&content, 0, "$era{name}",
                                       CurrentEra().name);
  }
  return base::MakeRefCounted<base::RefCountedString>(std::move(content));
}

// The old print window shows the preview in the viewer of today, which is part
// of Chromium's page.
bool IsChromiumsFile(const std::string& host, const std::string& path) {
  return host == chrome::kChromeUIPrintHost &&
         (path.starts_with("pdf/") || path == "strings.m.js");
}

// "chrome://history exists, and this is how to make one."
class ClassicPageConfig : public content::WebUIConfig {
 public:
  // `original` is Chromium's own version of the page, if it has one.
  ClassicPageConfig(std::string_view host,
                    std::unique_ptr<content::WebUIConfig> original)
      : WebUIConfig(content::kChromeUIScheme, host),
        original_(std::move(original)) {}

  bool IsWebUIEnabled(content::BrowserContext* browser_context) override {
    return !original_ || original_->IsWebUIEnabled(browser_context);
  }

  // The viewer inside the print window isn't a print window.
  bool ShouldHandleURL(const GURL& url) override {
    return host() != chrome::kChromeUIPrintHost || !original_ ||
           original_->ShouldHandleURL(url);
  }

  std::unique_ptr<content::WebUIConfig> TakeOriginal() {
    return std::move(original_);
  }

  // A mistake in your script shouldn't close the browser.
  bool ShouldCrashOnJavascriptErrorInDevelopmentBuild() const override {
    return false;
  }

  std::unique_ptr<content::WebUIController> CreateWebUIController(
      content::WebUI* web_ui,
      const GURL& url) override {
    // Chromium's own page is still made, but its files aren't used. That way
    // its half in the browser keeps answering chrome.send().
    std::unique_ptr<content::WebUIController> controller =
        original_ ? original_->CreateWebUIController(web_ui, url)
                  : std::make_unique<content::WebUIController>(web_ui);
    content::BindingsPolicySet bindings = web_ui->GetBindings();
    bindings.Put(content::BindingsPolicyValue::kWebUi);  // chrome.send()
    web_ui->SetBindings(bindings);

    if (host() == "memory") {
      web_ui->AddMessageHandler(MakeMemoryHandler());
    } else if (host() == "eras") {
      web_ui->AddMessageHandler(MakeErasHandler());
    } else if (host() == kClassicSettingsHost) {
      web_ui->AddMessageHandler(MakeSettingsHandler());
    }

    Profile* profile = Profile::FromWebUI(web_ui);
    // Icons of sites: chrome://favicon/http://example.com/
    content::URLDataSource::Add(
        profile, std::make_unique<FaviconSource>(
                     profile, chrome::FaviconUrlFormat::kFaviconLegacy));
    // The browser's theme: chrome://theme/css/classic_theme.css
    content::URLDataSource::Add(profile,
                                std::make_unique<ThemeSource>(profile));
    // Icons of files: chrome://fileicon/?path=C%3A%5Cexample.txt
    content::URLDataSource::Add(profile, std::make_unique<FileIconSource>());

    // This takes the place of the source that the original just added.
    content::WebUIDataSource* source =
        content::WebUIDataSource::CreateAndAdd(profile, host());
#if BUILDFLAG(ENABLE_PRINT_PREVIEW)
    if (host() == chrome::kChromeUIPrintHost) {
      printing::SetUpSourceForClassicPrintPage(source, profile);
    }
#endif
    source->SetRequestFilter(
        base::BindRepeating(
            [](const std::string& host, const std::string& path) {
              return !IsChromiumsFile(host, path);
            },
            host()),
        base::BindRepeating(
            [](const std::string& host, const std::string& path,
               content::WebUIDataSource::GotDataCallback callback) {
              // Look it up every time: the folder can have moved to another
              // era.
              const auto& pages = CurrentEra().pages;
              const auto page = pages.find(host);
              if (page == pages.end()) {
                std::move(callback).Run(nullptr);
                return;
              }
              base::ThreadPool::PostTaskAndReplyWithResult(
                  FROM_HERE,
                  {base::MayBlock(), base::TaskPriority::USER_BLOCKING},
                  base::BindOnce(&ReadPageFile,
                                 base::Unretained(&EraForPage(host)),
                                 page->second, path),
                  std::move(callback));
            },
            host()));

    // Old pages have scripts inside their HTML, onclick="..." and innerHTML.
    // Still nothing from the web.
    source->DisableTrustedTypesCSP();
    source->OverrideContentSecurityPolicy(
        network::mojom::CSPDirectiveName::ScriptSrc,
        "script-src chrome://resources 'self' 'unsafe-inline' 'unsafe-eval';");
    return controller;
  }

 private:
  std::unique_ptr<content::WebUIConfig> original_;
};

// The pages that are ours now.
std::map<std::string, raw_ptr<ClassicPageConfig>>& OurPages() {
  static base::NoDestructor<std::map<std::string, raw_ptr<ClassicPageConfig>>>
      pages;
  return *pages;
}

GURL PageUrl(const std::string& host) {
  return GURL(base::StrCat({"chrome://", host}));
}

}  // namespace

void RegisterClassicPages() {
  UpdateClassicPages();
}

void UpdateClassicPages() {
  auto& map = content::WebUIConfigMap::GetInstance();
  const auto& pages = CurrentEra().pages;

  for (const auto& [host, folder] : pages) {
    if (OurPages().contains(host)) {
      continue;
    }
    const GURL url = PageUrl(host);
    if (!url.is_valid() || url.GetHost() != host) {
      LOG(ERROR) << "Classic: not a possible page name: " << host;
      continue;
    }
    auto config =
        std::make_unique<ClassicPageConfig>(host, map.RemoveConfig(url));
    OurPages()[host] = config.get();
    map.AddWebUIConfig(std::move(config));
  }

  for (auto it = OurPages().begin(); it != OurPages().end();) {
    if (pages.contains(it->first)) {
      ++it;
      continue;
    }
    std::unique_ptr<content::WebUIConfig> original = it->second->TakeOriginal();
    it->second = nullptr;
    // An open tab can still use ours, so it isn't deleted.
    static base::NoDestructor<
        std::vector<std::unique_ptr<content::WebUIConfig>>>
        old;
    old->push_back(map.RemoveConfig(PageUrl(it->first)));
    if (original) {
      map.AddWebUIConfig(std::move(original));
    }
    it = OurPages().erase(it);
  }
}

}  // namespace classic
