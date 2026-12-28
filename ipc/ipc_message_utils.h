// Copyright 2012 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// PPAPI revival shim.
//
// Upstream renamed //ipc/ipc_message_utils.h to //ipc/param_traits_utils.h.
// The vendored PPAPI code and the restored legacy-IPC headers still use the old
// path, so this forwards. 159's param_traits_utils.h is a strict superset of
// 142's ipc_message_utils.h for everything PPAPI needs (DictValue/ListValue/
// IdType traits are all present under their post-rename names).
//
// Do NOT re-add definitions here: both headers are reachable from the same TU
// (ipc/ipc_message_macros.h and ppapi/proxy/ppapi_messages.h both get here).

#ifndef IPC_IPC_MESSAGE_UTILS_H_
#define IPC_IPC_MESSAGE_UTILS_H_

#include "ipc/param_traits_utils.h"

#endif  // IPC_IPC_MESSAGE_UTILS_H_