// Copyright 2012 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef GPU_IPC_COMMON_GPU_COMMAND_BUFFER_TRAITS_H_
#define GPU_IPC_COMMON_GPU_COMMAND_BUFFER_TRAITS_H_

// SPIKE-ADAPTED for Chromium 159. Upstream deleted this file when PPAPI went
// away at M140. Restored only to the extent //ppapi/proxy needs it.
// Compared to the 142 original this drops:
//   * ParamTraits<gpu::MailboxHolder>       -- gpu::MailboxHolder no longer
//     exists anywhere in 159, and ppapi never used it.
//   * ParamTraits<gpu::GpuMemoryBufferFormatSet> -- type no longer exists in
//     159 (gpu::Capabilities lost its gpu_memory_buffer_formats member).
//   * ParamTraits<gpu::VulkanYCbCrInfo>     -- still exists in 159 but only as
//     a mojom struct; ppapi never used it, and pulling it in would add a
//     //gpu/vulkan dependency for nothing.

#include "gpu/ipc/common/gpu_command_buffer_traits_multi.h"
#include "gpu/ipc/common/gpu_ipc_common_export.h"
#include "ipc/ipc_message_utils.h"
#include "ipc/param_traits.h"

namespace gpu {
struct Mailbox;
struct SyncToken;
}  // namespace gpu

namespace IPC {

template <>
struct GPU_IPC_COMMON_EXPORT ParamTraits<gpu::SyncToken> {
  using param_type = gpu::SyncToken;
  static void Write(base::Pickle* m, const param_type& p);
  static bool Read(const base::Pickle* m,
                   base::PickleIterator* iter,
                   param_type* p);
};

template <>
struct GPU_IPC_COMMON_EXPORT ParamTraits<gpu::Mailbox> {
  using param_type = gpu::Mailbox;
  static void Write(base::Pickle* m, const param_type& p);
  static bool Read(const base::Pickle* m,
                   base::PickleIterator* iter,
                   param_type* p);
};

}  // namespace IPC

#endif  // GPU_IPC_COMMON_GPU_COMMAND_BUFFER_TRAITS_H_