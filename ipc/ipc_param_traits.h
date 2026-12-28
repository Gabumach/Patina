// Copyright 2010 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// PPAPI revival shim.
//
// Upstream renamed //ipc/ipc_param_traits.h to //ipc/param_traits.h at some
// point after M142. The vendored PPAPI code (and the restored legacy-IPC
// headers) still use the old path, so this file forwards to the new one.
//
// Do NOT re-add a definition of IPC::ParamTraits here: //ipc/param_traits.h
// already provides it, and both headers are reachable from the same
// translation unit (e.g. ipc/ipc_message_utils.h pulls in both).

#ifndef IPC_IPC_PARAM_TRAITS_H_
#define IPC_IPC_PARAM_TRAITS_H_

#include "ipc/param_traits.h"

#endif  // IPC_IPC_PARAM_TRAITS_H_