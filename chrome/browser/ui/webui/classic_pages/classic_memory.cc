// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/classic_pages/classic_memory.h"

#include "build/build_config.h"

#if BUILDFLAG(IS_WIN)
#include <windows.h>

#include <psapi.h>
#include <tlhelp32.h>
#endif

#include <algorithm>
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "base/process/process.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/thread_pool.h"
#include "base/values.h"
#include "chrome/browser/memory_details.h"
#include "components/version_info/version_info.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/render_process_host.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_message_handler.h"
#include "content/public/common/process_type.h"
#include "ui/classic/brand.h"

#if BUILDFLAG(IS_WIN)
#include "base/file_version_info.h"
#include "base/win/scoped_handle.h"
#endif

namespace classic {

namespace {

// One of our processes.
struct OurProcess {
  base::ProcessId pid;
  bool is_browser;
  // The one that shows this page. Not counted in the sum.
  bool is_diagnostics;
  std::string name;
  std::vector<std::u16string> titles;
};

// In KB, as Chrome 5 counted. Chrome 5: base::ProcessMetrics::
// GetWorkingSetKBytes() and GetCommittedKBytes()
struct Usage {
  // Really in memory: only for this process, could be shared, and is shared.
  size_t working_private = 0;
  size_t working_shareable = 0;
  size_t working_shared = 0;
  // Reserved in the page file: private, and mapped files.
  size_t committed_private = 0;
  size_t committed_mapped = 0;

  void Add(const Usage& other) {
    working_private += other.working_private;
    working_shareable += other.working_shareable;
    working_shared += other.working_shared;
    committed_private += other.committed_private;
    committed_mapped += other.committed_mapped;
  }

  base::DictValue ToValue() const {
    return base::DictValue()
        .Set("ws_priv", static_cast<double>(working_private))
        .Set("ws_shareable", static_cast<double>(working_shareable))
        .Set("ws_shared", static_cast<double>(working_shared))
        .Set("comm_priv", static_cast<double>(committed_private))
        .Set("comm_map", static_cast<double>(committed_mapped));
  }
};

#if BUILDFLAG(IS_WIN)
constexpr size_t kPageKb = 4;

std::optional<Usage> Measure(HANDLE process) {
  Usage usage;

  // The list of pages grows while we ask for it.
  std::vector<ULONG_PTR> buffer(64 * 1024);
  bool done = false;
  for (int i = 0; i < 5 && !done; ++i) {
    const DWORD bytes = static_cast<DWORD>(buffer.size() * sizeof(ULONG_PTR));
    done = ::QueryWorkingSet(process, buffer.data(), bytes);
    if (!done) {
      if (::GetLastError() != ERROR_BAD_LENGTH) {
        return std::nullopt;
      }
      // It says how many there are.
      buffer.resize(buffer[0] + buffer[0] / 4 + 1024);
    }
  }
  if (!done) {
    return std::nullopt;
  }
  const size_t count = std::min<size_t>(buffer[0], buffer.size() - 1);
  for (size_t i = 1; i <= count; ++i) {
    PSAPI_WORKING_SET_BLOCK page;
    page.Flags = buffer[i];
    if (!page.Shared) {
      usage.working_private += kPageKb;
      continue;
    }
    usage.working_shareable += kPageKb;
    if (page.ShareCount > 1) {
      usage.working_shared += kPageKb;
    }
  }

  MEMORY_BASIC_INFORMATION info;
  uintptr_t address = 0;
  while (::VirtualQueryEx(process, reinterpret_cast<const void*>(address),
                          &info, sizeof(info)) == sizeof(info)) {
    if (info.State == MEM_COMMIT) {
      if (info.Type == MEM_PRIVATE) {
        usage.committed_private += info.RegionSize / 1024;
      } else if (info.Type == MEM_MAPPED) {
        usage.committed_mapped += info.RegionSize / 1024;
      }
    }
    const uintptr_t next =
        reinterpret_cast<uintptr_t>(info.BaseAddress) + info.RegionSize;
    if (next <= address) {
      break;
    }
    address = next;
  }
  return usage;
}

base::win::ScopedHandle Open(DWORD pid) {
  return base::win::ScopedHandle(
      ::OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid));
}

base::FilePath PathOf(HANDLE process) {
  wchar_t path[MAX_PATH];
  DWORD size = MAX_PATH;
  return ::QueryFullProcessImageNameW(process, 0, path, &size)
             ? base::FilePath(base::FilePath::StringViewType(path, size))
             : base::FilePath();
}

// Chrome 5 also looked for "Konqueror" on Linux.
struct Browser {
  const wchar_t* exe;
  const char* name;
};
constexpr auto kOtherBrowsers = std::to_array<Browser>({
    {L"iexplore.exe", "IE"},
    {L"firefox.exe", "Firefox"},
    {L"opera.exe", "Opera"},
    {L"safari.exe", "Safari"},
    {L"chrome.exe", "Google Chrome"},
    {L"msedge.exe", "Edge"},
});
#endif  // BUILDFLAG(IS_WIN)

// On a background thread: it takes a while.
base::DictValue MeasureAll(std::vector<OurProcess> ours) {
  base::ListValue browsers;
  base::ListValue processes;
#if BUILDFLAG(IS_WIN)
  Usage sum;
  int count = 0;
  for (const OurProcess& process : ours) {
    const base::win::ScopedHandle handle = Open(process.pid);
    const std::optional<Usage> usage =
        handle.is_valid() ? Measure(handle.get()) : std::nullopt;
    if (!usage) {
      continue;  // Gone in the meantime.
    }
    if (!process.is_diagnostics) {
      sum.Add(*usage);
      ++count;
    }
    base::ListValue titles;
    for (const std::u16string& title : process.titles) {
      titles.Append(title);
    }
    base::DictValue value = usage->ToValue();
    value.Set("pid", static_cast<int>(process.pid));
    value.Set("name", process.is_diagnostics ? process.name + " (diagnostics)"
                                             : process.name);
    value.Set("titles", std::move(titles));
    if (process.is_browser) {
      processes.Insert(processes.begin(), base::Value(std::move(value)));
    } else {
      processes.Append(std::move(value));
    }
  }
  browsers.Append(sum.ToValue()
                      .Set("name", LongName())
                      .Set("version", version_info::GetVersionNumber())
                      .Set("processes", count));

  struct Other {
    Usage usage;
    int count = 0;
    std::string version;
  };
  std::map<size_t, Other> others;
  const base::FilePath our_path = PathOf(::GetCurrentProcess());
  const base::win::ScopedHandle snapshot(
      ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
  PROCESSENTRY32 entry = {.dwSize = sizeof(entry)};
  for (bool more =
           snapshot.is_valid() && ::Process32First(snapshot.get(), &entry);
       more; more = ::Process32Next(snapshot.get(), &entry)) {
    for (size_t i = 0; i < kOtherBrowsers.size(); ++i) {
      if (_wcsicmp(entry.szExeFile, kOtherBrowsers[i].exe) != 0) {
        continue;
      }
      const base::win::ScopedHandle handle = Open(entry.th32ProcessID);
      if (!handle.is_valid()) {
        break;
      }
      const base::FilePath path = PathOf(handle.get());
      // chrome.exe is our name too.
      if (path.empty() || base::FilePath::CompareEqualIgnoreCase(
                              path.value(), our_path.value())) {
        break;
      }
      const std::optional<Usage> usage = Measure(handle.get());
      if (!usage) {
        break;
      }
      Other& other = others[i];
      other.usage.Add(*usage);
      if (++other.count == 1) {
        if (const auto version = FileVersionInfo::CreateFileVersionInfo(path)) {
          other.version = base::UTF16ToUTF8(version->product_version());
        }
      }
      break;
    }
  }
  for (const auto& [index, other] : others) {
    browsers.Append(other.usage.ToValue()
                        .Set("name", kOtherBrowsers[index].name)
                        .Set("version", other.version)
                        .Set("processes", other.count));
  }
#endif  // BUILDFLAG(IS_WIN)
  return base::DictValue()
      .Set("browsers", std::move(browsers))
      .Set("processes", std::move(processes));
}

// Finds out which processes we have, and what's in them.
class OurProcesses : public MemoryDetails {
 public:
  using Callback = base::OnceCallback<void(std::vector<OurProcess>)>;

  OurProcesses(base::ProcessId diagnostics, Callback callback)
      : diagnostics_(diagnostics), callback_(std::move(callback)) {}

  void OnDetailsAvailable() override {
    std::vector<OurProcess> ours;
    for (const ProcessMemoryInformation& info : ChromeBrowser()->processes) {
      // Another browser that has the same file name.
      if (info.process_type == content::PROCESS_TYPE_UNKNOWN) {
        continue;
      }
      ours.push_back(
          {.pid = info.pid,
           .is_browser = info.process_type == content::PROCESS_TYPE_BROWSER,
           .is_diagnostics = info.pid == diagnostics_,
           .name = ProcessMemoryInformation::GetFullTypeNameInEnglish(
               info.process_type, info.renderer_type),
           .titles = info.titles});
    }
    std::move(callback_).Run(std::move(ours));
  }

 private:
  ~OurProcesses() override = default;

  const base::ProcessId diagnostics_;
  Callback callback_;
};

class MemoryHandler : public content::WebUIMessageHandler {
 public:
  // content::WebUIMessageHandler:
  void RegisterMessages() override {
    web_ui()->RegisterMessageCallback(
        "getMemory", base::BindRepeating(&MemoryHandler::HandleGetMemory,
                                         base::Unretained(this)));
  }

  void OnJavascriptDisallowed() override { weak_factory_.InvalidateWeakPtrs(); }

 private:
  void HandleGetMemory(const base::ListValue& args) {
    AllowJavascript();
    const base::ProcessId page = web_ui()
                                     ->GetWebContents()
                                     ->GetPrimaryMainFrame()
                                     ->GetProcess()
                                     ->GetProcess()
                                     .Pid();
    base::MakeRefCounted<OurProcesses>(
        page, base::BindOnce(&MemoryHandler::GotProcesses,
                             weak_factory_.GetWeakPtr(), args[0].Clone()))
        ->StartFetch();
  }

  void GotProcesses(base::Value callback_id, std::vector<OurProcess> ours) {
    base::ThreadPool::PostTaskAndReplyWithResult(
        FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
        base::BindOnce(&MeasureAll, std::move(ours)),
        base::BindOnce(&MemoryHandler::Answer, weak_factory_.GetWeakPtr(),
                       std::move(callback_id)));
  }

  void Answer(base::Value callback_id, base::DictValue answer) {
    ResolveJavascriptCallback(callback_id, answer);
  }

  base::WeakPtrFactory<MemoryHandler> weak_factory_{this};
};

}  // namespace

std::unique_ptr<content::WebUIMessageHandler> MakeMemoryHandler() {
  return std::make_unique<MemoryHandler>();
}

}  // namespace classic
