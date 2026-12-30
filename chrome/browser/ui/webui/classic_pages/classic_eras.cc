// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/classic_pages/classic_eras.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/files/file_enumerator.h"
#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/logging.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/task/thread_pool.h"
#include "base/values.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/ui/webui/flags/look_flags.h"
#include "components/webui/flags/pref_service_flags_storage.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_message_handler.h"
#include "third_party/zlib/google/zip.h"
#include "ui/classic/era_files.h"
#include "ui/classic/look.h"
#include "ui/shell_dialogs/select_file_dialog.h"
#include "ui/shell_dialogs/select_file_policy.h"
#include "ui/shell_dialogs/selected_file_info.h"

namespace classic {

namespace {

constexpr char kEraJson[] = "era.json";

bool IsBuiltIn(std::string_view name) {
  return name == "5" || name == "14" || name == "25" || name == "47" ||
         name == "66";
}

// The name is a folder's and ends up in addresses.
bool IsGoodName(std::string_view name) {
  return !name.empty() && name.size() <= 40 &&
         base::ContainsOnlyChars(name,
                                 "abcdefghijklmnopqrstuvwxyz0123456789-_");
}

// On a background thread. What chrome://eras shows of every era.
base::ListValue ReadEras(std::vector<std::string> names) {
  base::ListValue eras;
  for (const std::string& name : names) {
    const base::FilePath folder =
        ErasFolder().Append(base::FilePath::FromUTF8Unsafe(name));
    base::DictValue era;
    era.Set("name", name);
    era.Set("built_in", IsBuiltIn(name));
    std::string text;
    if (base::ReadFileToString(folder.AppendASCII(kEraJson), &text)) {
      const std::optional<base::DictValue> json = base::JSONReader::ReadDict(
          text, base::JSON_PARSE_CHROMIUM_EXTENSIONS |
                    base::JSON_ALLOW_TRAILING_COMMAS);
      for (const char* key : {"title", "about"}) {
        const std::string* const value = json ? json->FindString(key) : nullptr;
        if (value) {
          era.Set(key, *value);
        }
      }
    }
    eras.Append(std::move(era));
  }
  return eras;
}

struct ImportResult {
  std::string name;
  std::string error;
};

// On a background thread. Unpacks to a folder of its own first: classic/eras is
// watched, and would show a half finished era.
ImportResult ImportZip(const base::FilePath& zip_file) {
  base::ScopedTempDir temp;
  if (!temp.CreateUniqueTempDir() || !zip::Unzip(zip_file, temp.GetPath())) {
    return {.error = "This file can't be unpacked. It has to be a .zip."};
  }

  // The files themselves, or one folder with them.
  base::FilePath from = temp.GetPath();
  base::FilePath named_after = zip_file.BaseName().RemoveExtension();
  if (!base::PathExists(from.AppendASCII(kEraJson))) {
    base::FileEnumerator folders(from, /*recursive=*/false,
                                 base::FileEnumerator::DIRECTORIES);
    from.clear();
    for (base::FilePath folder = folders.Next(); !folder.empty();
         folder = folders.Next()) {
      if (base::PathExists(folder.AppendASCII(kEraJson))) {
        if (!from.empty()) {
          return {.error = "There's more than one era in this file."};
        }
        from = folder;
        named_after = folder.BaseName();
      }
    }
    if (from.empty()) {
      return {.error = "There's no era in this file: no era.json."};
    }
  }

  std::string name = base::ToLowerASCII(named_after.AsUTF8Unsafe());
  base::ReplaceChars(name, " .", "-", &name);
  if (!IsGoodName(name)) {
    return {.error =
                "The era's folder needs a short name with only letters, "
                "numbers and dashes."};
  }
  // Never over one that's there.
  const base::FilePath eras = ErasFolder();
  const std::string wanted = name;
  for (int i = 2; IsBuiltIn(name) || base::PathExists(eras.AppendASCII(name));
       ++i) {
    name = base::StrCat({wanted, "-", base::NumberToString(i)});
  }
  if (!base::CopyDirectory(from, eras.AppendASCII(name), /*recursive=*/true)) {
    return {.error = "The era can't be copied to " + eras.AsUTF8Unsafe() + "."};
  }
  return {.name = name};
}

class ErasHandler : public content::WebUIMessageHandler,
                    public ui::SelectFileDialog::Listener {
 public:
  ErasHandler() = default;
  ~ErasHandler() override {
    if (dialog_) {
      dialog_->ListenerDestroyed();
    }
  }

  // content::WebUIMessageHandler:
  void RegisterMessages() override {
    web_ui()->RegisterMessageCallback(
        "getEras", base::BindRepeating(&ErasHandler::HandleGetEras,
                                       base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "setLook", base::BindRepeating(&ErasHandler::HandleSetLook,
                                       base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "importEra", base::BindRepeating(&ErasHandler::HandleImportEra,
                                         base::Unretained(this)));
  }

  void OnJavascriptDisallowed() override { weak_factory_.InvalidateWeakPtrs(); }

 private:
  // The same place as chrome://flags.
  static flags_ui::PrefServiceFlagsStorage Storage() {
    return flags_ui::PrefServiceFlagsStorage(g_browser_process->local_state());
  }

  void HandleGetEras(const base::ListValue& args) {
    AllowJavascript();
    std::vector<std::string> names = CurrentEra().all_eras;
    base::ThreadPool::PostTaskAndReplyWithResult(
        FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_BLOCKING},
        base::BindOnce(&ReadEras, std::move(names)),
        base::BindOnce(&ErasHandler::GotEras, weak_factory_.GetWeakPtr(),
                       args[0].Clone()));
  }

  void GotEras(base::Value callback_id, base::ListValue eras) {
    base::DictValue answer;
    answer.Set("eras", std::move(eras));
    answer.Set("current", CurrentEra().name);
    // "window-frame@2" -> looks["window-frame"] = 2
    base::DictValue looks;
    for (const std::string& flag : Storage().GetFlags()) {
      if (flag == "classic-pages") {
        answer.Set("pages", Storage().GetStringFlag(flag));
      }
      const size_t at = flag.find('@');
      int choice = 0;
      if (at != std::string::npos &&
          base::StringToInt(std::string_view(flag).substr(at + 1), &choice)) {
        looks.Set(flag.substr(0, at), choice);
      }
    }
    answer.Set("looks", std::move(looks));
    // For who makes one: what's wrong in its files, and what isn't in its menus.
    const auto to_list = [](const std::vector<std::string>& texts) {
      base::ListValue list;
      for (const std::string& text : texts) {
        list.Append(text);
      }
      return list;
    };
    base::ListValue problems = to_list(CurrentEra().problems);
    for (const std::string& text : CurrentEra().menu_problems) {
      problems.Append(text);
    }
    answer.Set("problems", std::move(problems));
    answer.Set("notes", to_list(CurrentEra().menu_notes));
    ResolveJavascriptCallback(callback_id, answer);
  }

  void HandleSetLook(const base::ListValue& args) {
    if (args.size() != 2 || !args[0].is_string()) {
      return;
    }
    flags_ui::PrefServiceFlagsStorage storage = Storage();
    const std::string& flag = args[0].GetString();
    if ((flag == "classic-era" || flag == "classic-pages") &&
        args[1].is_string()) {
      const std::string& text = args[1].GetString();
      storage.SetStringFlag(flag, text);
      SetLookFlag(storage, flag, /*enable=*/!text.empty());
    } else if (args[1].is_int()) {
      SetLookFlag(
          storage,
          base::StrCat({flag, "@", base::NumberToString(args[1].GetInt())}),
          /*enable=*/true);
    }
    ShowLookFlags(storage);
  }

  void HandleImportEra(const base::ListValue& args) {
    AllowJavascript();
    if (dialog_) {
      ResolveJavascriptCallback(args[0], base::DictValue());
      return;
    }
    callback_id_ = args[0].Clone();
    dialog_ = ui::SelectFileDialog::Create(this, /*policy=*/nullptr);
    ui::SelectFileDialog::FileTypeInfo types;
    types.extensions = {{FILE_PATH_LITERAL("zip")}};
    dialog_->SelectFile(ui::SelectFileDialog::SELECT_OPEN_FILE,
                        std::u16string(), base::FilePath(), &types, 1,
                        FILE_PATH_LITERAL("zip"),
                        web_ui()->GetWebContents()->GetTopLevelNativeWindow());
  }

  // ui::SelectFileDialog::Listener:
  void FileSelected(const ui::SelectedFileInfo& file, int index) override {
    dialog_.reset();
    base::ThreadPool::PostTaskAndReplyWithResult(
        FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
        base::BindOnce(&ImportZip, file.path()),
        base::BindOnce(&ErasHandler::Imported, weak_factory_.GetWeakPtr()));
  }

  void FileSelectionCanceled() override {
    dialog_.reset();
    Imported({});
  }

  void Imported(ImportResult result) {
    if (!IsJavascriptAllowed()) {
      return;
    }
    base::DictValue answer;
    if (!result.name.empty()) {
      answer.Set("name", result.name);
    }
    if (!result.error.empty()) {
      answer.Set("error", result.error);
    }
    ResolveJavascriptCallback(callback_id_, answer);
  }

  scoped_refptr<ui::SelectFileDialog> dialog_;
  base::Value callback_id_;
  base::WeakPtrFactory<ErasHandler> weak_factory_{this};
};

}  // namespace

std::unique_ptr<content::WebUIMessageHandler> MakeErasHandler() {
  return std::make_unique<ErasHandler>();
}

base::FilePath EraPreviewFile(std::string_view path) {
  constexpr std::string_view kStart = "preview/";
  constexpr std::string_view kEnd = ".png";
  if (!path.starts_with(kStart) || !path.ends_with(kEnd)) {
    return base::FilePath();
  }
  path.remove_prefix(kStart.size());
  path.remove_suffix(kEnd.size());
  if (path.empty() || path.find_first_of("/\\.:") != std::string_view::npos) {
    return base::FilePath();
  }
  return ErasFolder()
      .Append(base::FilePath::FromUTF8Unsafe(path))
      .AppendASCII("preview.png");
}

}  // namespace classic
