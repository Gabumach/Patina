// Copyright 2012 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// PPAPI revival shim.
//
// Upstream renamed //ipc/ipc_message_protobuf_utils.h to //ipc/param_traits_protobuf_utils.h.
// The vendored PPAPI code and the restored legacy-IPC headers still use the old
// path, so this forwards. Do NOT re-add definitions here: the new header
// already provides them and both are reachable from the same TU.

#ifndef IPC_PARAM_TRAITS_PROTOBUF_UTILS_H_SHIM_
#define IPC_PARAM_TRAITS_PROTOBUF_UTILS_H_SHIM_

#include "ipc/param_traits_protobuf_utils.h"

#endif  // IPC_PARAM_TRAITS_PROTOBUF_UTILS_H_SHIM_