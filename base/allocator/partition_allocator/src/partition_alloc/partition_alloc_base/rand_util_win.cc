// Copyright 2012 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "partition_alloc/partition_alloc_base/rand_util.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <limits>

#include "partition_alloc/partition_alloc_base/check.h"
#include "partition_alloc/partition_alloc_base/cxx_wrapper/algorithm.h"

// Prototype for ProcessPrng.
// See: https://learn.microsoft.com/en-us/windows/win32/seccng/processprng
extern "C" {
BOOL WINAPI ProcessPrng(PBYTE pbData, SIZE_T cbData);
}

namespace partition_alloc::internal::base {

namespace {

using RtlGenRandomFunction = BOOLEAN(NTAPI*)(PVOID, ULONG);
RtlGenRandomFunction g_rtl_gen_random = nullptr;

// The allocator only asks for a few bytes at a time.
BOOL WINAPI RtlGenRandomAsProcessPrng(PBYTE data, SIZE_T size) {
  PA_BASE_CHECK(size <= std::numeric_limits<ULONG>::max());
  return g_rtl_gen_random(data, static_cast<ULONG>(size));
}

}  // namespace

void RandBytes(void* output, size_t output_length) {
  // Import bcryptprimitives directly rather than cryptbase to avoid opening a
  // handle to \\Device\KsecDD in the renderer.
  // Note: we cannot use a magic static here as PA runs too early in process
  // startup, but this should be safe as the process will be single-threaded
  // when this first runs.
  static decltype(&ProcessPrng) process_prng_fn = nullptr;
  if (!process_prng_fn) {
    if (HMODULE hmod = LoadLibraryW(L"bcryptprimitives.dll")) {
      process_prng_fn = reinterpret_cast<decltype(&ProcessPrng)>(
          GetProcAddress(hmod, "ProcessPrng"));
    }
    if (!process_prng_fn) {
      // Windows 7 only has the older one.
      g_rtl_gen_random = reinterpret_cast<RtlGenRandomFunction>(
          GetProcAddress(LoadLibraryW(L"advapi32.dll"), "SystemFunction036"));
      PA_BASE_CHECK(g_rtl_gen_random);
      process_prng_fn = &RtlGenRandomAsProcessPrng;
    }
  }
  BOOL success = process_prng_fn(static_cast<BYTE*>(output), output_length);
  // ProcessPrng is documented to always return TRUE.
  PA_BASE_CHECK(success);
}

}  // namespace partition_alloc::internal::base
