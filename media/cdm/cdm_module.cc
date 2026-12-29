// Copyright 2017 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "media/cdm/cdm_module.h"

#include "base/files/file_util.h"
#include "base/logging.h"
#include "base/memory/ptr_util.h"
#include "base/metrics/histogram_macros.h"
#include "base/notreached.h"
#include "base/time/time.h"
#include "base/trace_event/trace_event.h"
#include "build/build_config.h"
#include "components/crash/core/common/crash_key.h"
#include "load_cdm_uma_helper.h"

#if BUILDFLAG(IS_WIN)
#include <windows.h>

#include "base/win/pe_image.h"
#include "base/win/windows_version.h"
#endif

#if BUILDFLAG(ENABLE_CDM_HOST_VERIFICATION)
#include "base/feature_list.h"
#include "media/base/media_switches.h"
#include "media/cdm/cdm_host_files.h"
#endif  // BUILDFLAG(ENABLE_CDM_HOST_VERIFICATION)

// INITIALIZE_CDM_MODULE is a macro in api/content_decryption_module.h.
// However, we need to pass it as a string to GetFunctionPointer(). The follow
// macro helps expanding it into a string.
#define STRINGIFY(X) #X
#define MAKE_STRING(X) STRINGIFY(X)

namespace media {

namespace {

static CdmModule* g_cdm_module = nullptr;

// UMA report prefix
const char kUmaPrefix[] = "Media.EME.Cdm";

#if BUILDFLAG(IS_WIN)

typedef BOOLEAN (APIENTRY *RtlGenRandomFunc)(PVOID, ULONG);
static BOOL WINAPI My_ProcessPrng(PBYTE pbBuffer, SIZE_T cbBuffer) {
  HMODULE hAdvApi = GetModuleHandleW(L"advapi32.dll");
  if (!hAdvApi) {
    hAdvApi = ::LoadLibraryW(L"advapi32.dll");
  }
  if (hAdvApi) {
    RtlGenRandomFunc RtlGenRandom = reinterpret_cast<RtlGenRandomFunc>(
        ::GetProcAddress(hAdvApi, "SystemFunction036"));
    if (RtlGenRandom) {
      return RtlGenRandom(pbBuffer, static_cast<ULONG>(cbBuffer));
    }
  }
  return FALSE;
}

static BOOL WINAPI My_SetThreadInformation(HANDLE hThread,
                                           DWORD ThreadInformationClass,
                                           LPVOID ThreadInformation,
                                           DWORD ThreadInformationSize) {
  SetLastError(ERROR_SUCCESS);
  return TRUE;
}

static BOOL WINAPI My_GetProcessMitigationPolicy(HANDLE hProcess,
                                                 DWORD MitigationPolicy,
                                                 PVOID lpBuffer,
                                                 SIZE_T dwLength) {
  if (lpBuffer && dwLength > 0) {
    ZeroMemory(lpBuffer, dwLength);
  }
  SetLastError(ERROR_SUCCESS);
  return TRUE;
}

typedef FARPROC (WINAPI *GetProcAddressProc)(HMODULE hModule, LPCSTR lpProcName);
static GetProcAddressProc g_RealGetProcAddress = nullptr;

static FARPROC WINAPI My_GetProcAddress(HMODULE hModule, LPCSTR lpProcName) {
  if (!IS_INTRESOURCE(lpProcName)) {
    if (strcmp(lpProcName, "ProcessPrng") == 0) {
      return reinterpret_cast<FARPROC>(&My_ProcessPrng);
    }
    if (strcmp(lpProcName, "SetThreadInformation") == 0) {
      return reinterpret_cast<FARPROC>(&My_SetThreadInformation);
    }
    if (strcmp(lpProcName, "GetProcessMitigationPolicy") == 0) {
      return reinterpret_cast<FARPROC>(&My_GetProcessMitigationPolicy);
    }
  }

  return g_RealGetProcAddress ? g_RealGetProcAddress(hModule, lpProcName) : nullptr;
}

static bool ReplaceKernel32ExportName(const char* old_name, const char* new_name) {
  HMODULE hKernel32 = GetModuleHandleW(L"kernel32.dll");
  if (!hKernel32) return false;

  // Not ImageDirectoryEntryToData(): dbghelp.dll can't be loaded here.
  PIMAGE_EXPORT_DIRECTORY pExportDir =
      base::win::PEImage(hKernel32).GetExportDirectory();
  if (!pExportDir) return false;

  PDWORD pNames = (PDWORD)((PBYTE)hKernel32 + pExportDir->AddressOfNames);
  for (DWORD i = 0; i < pExportDir->NumberOfNames; i++) {
    char* pszName = (char*)((PBYTE)hKernel32 + pNames[i]);
    if (strcmp(pszName, old_name) == 0) {
      DWORD dwOldProtect = 0;
      size_t new_name_len = strlen(new_name) + 1;

      if (VirtualProtect(pszName, new_name_len, PAGE_READWRITE, &dwOldProtect)) {
        memcpy(pszName, new_name, new_name_len);
        VirtualProtect(pszName, new_name_len, dwOldProtect, &dwOldProtect);
        FlushInstructionCache(GetCurrentProcess(), pszName, new_name_len);
        return true;
      }
    }
  }
  return false;
}

#if defined(_WIN64)
static void* WriteTrampolineInKernel32(HMODULE hKernel32, void* target_func) {
  PIMAGE_DOS_HEADER pDos = (PIMAGE_DOS_HEADER)hKernel32;
  PIMAGE_NT_HEADERS pNt = (PIMAGE_NT_HEADERS)((PBYTE)hKernel32 + pDos->e_lfanew);

  PIMAGE_SECTION_HEADER pSec = IMAGE_FIRST_SECTION(pNt);
  for (WORD i = 0; i < pNt->FileHeader.NumberOfSections; i++, pSec++) {
    if (memcmp(pSec->Name, ".text", 5) == 0) {
      PBYTE pSecEnd = (PBYTE)hKernel32 + pSec->VirtualAddress + pSec->Misc.VirtualSize;
      PBYTE pTrampolineLocation = (PBYTE)(((uintptr_t)pSecEnd + 15) & ~15);

      DWORD dwOldProtect = 0;
      size_t trampSize = 14;
      if (VirtualProtect(pTrampolineLocation, trampSize, PAGE_EXECUTE_READWRITE, &dwOldProtect)) {
        BYTE code[14] = {
          0xFF, 0x25, 0x00, 0x00, 0x00, 0x00, // JMP [RIP+0]
          0,0,0,0,0,0,0,0
        };
        uintptr_t addr = reinterpret_cast<uintptr_t>(target_func);
        memcpy(&code[6], &addr, sizeof(addr));

        memcpy(pTrampolineLocation, code, trampSize);
        VirtualProtect(pTrampolineLocation, trampSize, dwOldProtect, &dwOldProtect);
        FlushInstructionCache(GetCurrentProcess(), pTrampolineLocation, trampSize);

        return pTrampolineLocation;
      }
    }
  }
  return nullptr;
}
#endif

static bool HookKernel32Export(const char* func_name, void* new_function) {
  HMODULE hKernel32 = GetModuleHandleW(L"kernel32.dll");
  if (!hKernel32) return false;

  void* actual_target = new_function;

#if defined(_WIN64)
  actual_target = WriteTrampolineInKernel32(hKernel32, new_function);
  if (!actual_target) return false;
#endif

  // Not ImageDirectoryEntryToData(): dbghelp.dll can't be loaded here.
  PIMAGE_EXPORT_DIRECTORY pExportDir =
      base::win::PEImage(hKernel32).GetExportDirectory();
  if (!pExportDir) return false;

  PDWORD pNames = (PDWORD)((PBYTE)hKernel32 + pExportDir->AddressOfNames);
  PWORD pOrdinals = (PWORD)((PBYTE)hKernel32 + pExportDir->AddressOfNameOrdinals);
  PDWORD pFunctions = (PDWORD)((PBYTE)hKernel32 + pExportDir->AddressOfFunctions);

  for (DWORD i = 0; i < pExportDir->NumberOfNames; i++) {
    char* pszName = (char*)((PBYTE)hKernel32 + pNames[i]);
    if (strcmp(pszName, func_name) == 0) {
      WORD ordinal = pOrdinals[i];
      DWORD dwOldProtect = 0;

      DWORD newRva = static_cast<DWORD>((PBYTE)actual_target - (PBYTE)hKernel32);

      if (VirtualProtect(&pFunctions[ordinal], sizeof(DWORD), PAGE_READWRITE, &dwOldProtect)) {
        pFunctions[ordinal] = newRva;
        VirtualProtect(&pFunctions[ordinal], sizeof(DWORD), dwOldProtect, &dwOldProtect);
        FlushInstructionCache(GetCurrentProcess(), &pFunctions[ordinal], sizeof(DWORD));
        return true;
      }
    }
  }
  return false;
}

static void PrepareHookWin7() {
  if (base::win::GetVersion() != base::win::Version::WIN7) {
    return;
  }

  static bool prepared = false;
  if (prepared) return;
  prepared = true;

  HMODULE hKernel32 = GetModuleHandleW(L"kernel32.dll");
  if (hKernel32) {
    g_RealGetProcAddress = reinterpret_cast<GetProcAddressProc>(
        ::GetProcAddress(hKernel32, "GetProcAddress"));
  }

  ReplaceKernel32ExportName("GetProcessPreferredUILanguages", "GetProcessMitigationPolicy");
  ReplaceKernel32ExportName("SetThreadIdealProcessorEx", "SetThreadInformation");

  HookKernel32Export("GetProcAddress", reinterpret_cast<void*>(&My_GetProcAddress));
}

static void PatchCdmImports(HMODULE hCdmModule) {
  if (!hCdmModule) return;

  if (base::win::GetVersion() != base::win::Version::WIN7) {
    return;
  }

  PIMAGE_IMPORT_DESCRIPTOR pImportDesc =
      base::win::PEImage(hCdmModule).GetFirstImportChunk();

  if (!pImportDesc) return;

  for (; pImportDesc->Name; pImportDesc++) {
    PSTR pszModName = (PSTR)((PBYTE)hCdmModule + pImportDesc->Name);

    if (_stricmp(pszModName, "kernel32.dll") == 0 ||
        _stricmp(pszModName, "bcryptprimitives.dll") == 0) {

      PIMAGE_THUNK_DATA pThunk = (PIMAGE_THUNK_DATA)((PBYTE)hCdmModule + pImportDesc->FirstThunk);
      PIMAGE_THUNK_DATA pOriginalThunk = (PIMAGE_THUNK_DATA)((PBYTE)hCdmModule + (pImportDesc->OriginalFirstThunk ? pImportDesc->OriginalFirstThunk : pImportDesc->FirstThunk));

      for (; pThunk->u1.Function; pThunk++, pOriginalThunk++) {
        if (IMAGE_SNAP_BY_ORDINAL(pOriginalThunk->u1.Ordinal)) {
          continue;
        }

        PIMAGE_IMPORT_BY_NAME pImport = (PIMAGE_IMPORT_BY_NAME)((PBYTE)hCdmModule + pOriginalThunk->u1.AddressOfData);
        if (!pImport) continue;

        LPCSTR pszFuncName = (LPCSTR)pImport->Name;

        FARPROC pTargetFunc = nullptr;

        if (strcmp(pszFuncName, "GetProcAddress") == 0) {
          pTargetFunc = reinterpret_cast<FARPROC>(&My_GetProcAddress);
        } else if (strcmp(pszFuncName, "ProcessPrng") == 0) {
          pTargetFunc = reinterpret_cast<FARPROC>(&My_ProcessPrng);
        } else if (strcmp(pszFuncName, "SetThreadInformation") == 0) {
          pTargetFunc = reinterpret_cast<FARPROC>(&My_SetThreadInformation);
        } else if (strcmp(pszFuncName, "GetProcessMitigationPolicy") == 0) {
          pTargetFunc = reinterpret_cast<FARPROC>(&My_GetProcessMitigationPolicy);
        }

        if (pTargetFunc) {
          DWORD dwOldProtect;
          if (VirtualProtect(&pThunk->u1.Function, sizeof(ULONG_PTR), PAGE_READWRITE, &dwOldProtect)) {
            pThunk->u1.Function = (ULONG_PTR)pTargetFunc;
            VirtualProtect(&pThunk->u1.Function, sizeof(ULONG_PTR), dwOldProtect, &dwOldProtect);
            FlushInstructionCache(GetCurrentProcess(), &pThunk->u1.Function, sizeof(ULONG_PTR));
          }
        }
      }
    }
  }
}
#endif  // BUILDFLAG(IS_WIN)

#if BUILDFLAG(ENABLE_CDM_HOST_VERIFICATION)
void InitCdmHostVerification(
    base::NativeLibrary cdm_library,
    const base::FilePath& cdm_path,
    const std::vector<CdmHostFilePath>& cdm_host_file_paths) {
  CHECK(cdm_library);

  CdmHostFiles cdm_host_files;
  cdm_host_files.Initialize(cdm_path, cdm_host_file_paths);

  auto status = cdm_host_files.InitVerification(cdm_library);

  UMA_HISTOGRAM_ENUMERATION("Media.EME.CdmHostVerificationStatus", status,
                            CdmHostFiles::Status::kStatusCount);
}
#endif  // BUILDFLAG(ENABLE_CDM_HOST_VERIFICATION)

}  // namespace

// static
CdmModule* CdmModule::GetInstance() {
  // The |cdm_module| will be leaked and we will not be able to call
  // |deinitialize_cdm_module_func_|. This is fine since it's never guaranteed
  // to be called, e.g. in the fast shutdown case.
  // TODO(xhwang): Find a better ownership model to make sure |cdm_module| is
  // destructed properly whenever possible (e.g. in non-fast-shutdown case).
  if (!g_cdm_module)
    g_cdm_module = new CdmModule();

  return g_cdm_module;
}

// static
void CdmModule::ResetInstanceForTesting() {
  if (!g_cdm_module)
    return;

  delete g_cdm_module;
  g_cdm_module = nullptr;
}

CdmModule::CdmModule() = default;

CdmModule::~CdmModule() {
  if (deinitialize_cdm_module_func_)
    deinitialize_cdm_module_func_();
}

CdmModule::CreateCdmFunc CdmModule::GetCreateCdmFunc() {
  if (!initialized_) {
    DLOG(ERROR) << __func__ << " called before CdmModule is initialized.";
    return nullptr;
  }

  // If initialization failed, nullptr will be returned.
  return create_cdm_func_;
}

void CdmModule::SetDebuggerAttached(bool is_debugger_attached) {
  is_debugger_attached_ = is_debugger_attached;
}

bool CdmModule::GetDebuggerAttached() const {
  return is_debugger_attached_;
}

#if BUILDFLAG(ENABLE_CDM_HOST_VERIFICATION)
bool CdmModule::Initialize(const base::FilePath& cdm_path,
                           std::vector<CdmHostFilePath> cdm_host_file_paths) {
#else
bool CdmModule::Initialize(const base::FilePath& cdm_path) {
#endif  // BUILDFLAG(ENABLE_CDM_HOST_VERIFICATION)
  DVLOG(1) << __func__ << ": cdm_path = " << cdm_path.value();
  CHECK(!initialized_) << "CdmModule can only be initialized once!";

  initialized_ = true;
  cdm_path_ = cdm_path;

#if BUILDFLAG(IS_WIN)
  PrepareHookWin7();
#endif

  // Load the CDM.
  base::TimeTicks start = base::TimeTicks::Now();
  library_ = base::ScopedNativeLibrary(cdm_path);
  base::TimeDelta load_time = base::TimeTicks::Now() - start;
  if (!library_.is_valid()) {
    LOG(ERROR) << "CDM at " << cdm_path.value() << " could not be loaded.";
    LOG(ERROR) << "Error: " << library_.GetError()->ToString();
    ReportLoadResult(kUmaPrefix, base::PathExists(cdm_path)
                                     ? CdmLoadResult::kLoadFailed
                                     : CdmLoadResult::kFileMissing);
    ReportLoadErrorCode(kUmaPrefix, library_.GetError());
    return false;
  }

#if BUILDFLAG(IS_WIN)
  PatchCdmImports(library_.get());
#endif

  // Only report load time for success loads.
  ReportLoadTime(kUmaPrefix, load_time);

  // Get function pointers.
  // TODO(xhwang): Define function names in macros to avoid typo errors.
  initialize_cdm_module_func_ = reinterpret_cast<InitializeCdmModuleFunc>(
      library_.GetFunctionPointer(MAKE_STRING(INITIALIZE_CDM_MODULE)));
  deinitialize_cdm_module_func_ = reinterpret_cast<DeinitializeCdmModuleFunc>(
      library_.GetFunctionPointer("DeinitializeCdmModule"));
  create_cdm_func_ = reinterpret_cast<CreateCdmFunc>(
      library_.GetFunctionPointer("CreateCdmInstance"));
  get_cdm_version_func_ = reinterpret_cast<GetCdmVersionFunc>(
      library_.GetFunctionPointer("GetCdmVersion"));

  if (!initialize_cdm_module_func_ || !deinitialize_cdm_module_func_ ||
      !create_cdm_func_ || !get_cdm_version_func_) {
    LOG(ERROR) << "Missing entry function in CDM at " << cdm_path.value();
    initialize_cdm_module_func_ = nullptr;
    deinitialize_cdm_module_func_ = nullptr;
    create_cdm_func_ = nullptr;
    get_cdm_version_func_ = nullptr;
    library_.reset();
    ReportLoadResult(kUmaPrefix, CdmLoadResult::kEntryPointMissing);
    return false;
  }

  // In case of crashes, provide CDM version to facilitate investigation.
  std::string cdm_version = get_cdm_version_func_();
  DVLOG(2) << __func__ << ": cdm_version = " << cdm_version;
  TRACE_EVENT1("media", "CdmModule::Initialize", "cdm_version", cdm_version);

  static crash_reporter::CrashKeyString<32> cdm_version_key("cdm-version");
  cdm_version_key.Set(cdm_version);

#if BUILDFLAG(IS_WIN)
  // Load DXVA before sandbox lockdown to give CDM access to Output Protection
  // Manager (OPM).
  ::LoadLibraryA("dxva2.dll");
#endif  // BUILDFLAG(IS_WIN)

#if BUILDFLAG(ENABLE_CDM_HOST_VERIFICATION)
  if (base::FeatureList::IsEnabled(media::kCdmHostVerification))
    InitCdmHostVerification(library_.get(), cdm_path_, cdm_host_file_paths);
#endif  // BUILDFLAG(ENABLE_CDM_HOST_VERIFICATION)

  ReportLoadResult(kUmaPrefix, CdmLoadResult::kLoadSuccess);
  return true;
}

void CdmModule::InitializeCdmModule() {
  CHECK(initialized_);
  CHECK(initialize_cdm_module_func_);
  TRACE_EVENT0("media", "CdmModule::InitializeCdmModule");
  initialize_cdm_module_func_();
}

}  // namespace media
