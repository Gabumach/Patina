// Copyright 2013 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "content/browser/renderer_host/pepper/pepper_security_helper.h"

#include "content/browser/security/cpsp/child_process_security_policy_impl.h"
#include "content/public/common/child_process_id.h"
#include "ppapi/c/ppb_file_io.h"

namespace content {

namespace {

// The checks take different types of process ids. These two make them alike.
template <typename CanRead,
          typename CanWrite,
          typename CanCreate,
          typename CanCreateReadWrite,
          typename FileID>
bool CanOpenFileWithPepperFlags(CanRead can_read,
                                CanWrite can_write,
                                CanCreate can_create,
                                CanCreateReadWrite can_create_read_write,
                                int pp_open_flags,
                                int child_id,
                                const FileID& file) {
  ChildProcessSecurityPolicyImpl* policy =
      ChildProcessSecurityPolicyImpl::GetInstance();
  const ChildProcessId id(child_id);

  bool pp_read = !!(pp_open_flags & PP_FILEOPENFLAG_READ);
  bool pp_write = !!(pp_open_flags & PP_FILEOPENFLAG_WRITE);
  bool pp_create = !!(pp_open_flags & PP_FILEOPENFLAG_CREATE);
  bool pp_truncate = !!(pp_open_flags & PP_FILEOPENFLAG_TRUNCATE);
  bool pp_exclusive = !!(pp_open_flags & PP_FILEOPENFLAG_EXCLUSIVE);
  bool pp_append = !!(pp_open_flags & PP_FILEOPENFLAG_APPEND);

  if (pp_read && !can_read(policy, id, file))
    return false;

  if (pp_write && !can_write(policy, id, file))
    return false;

  // TODO(tommycli): Maybe tighten up required permission. crbug.com/284792
  if (pp_append && !can_create_read_write(policy, id, file))
    return false;

  if (pp_truncate && !pp_write)
    return false;

  if (pp_create) {
    if (pp_exclusive) {
      return can_create(policy, id, file);
    } else {
      // Asks for too much, but this is the only grant that allows overwrite.
      return can_create_read_write(policy, id, file);
    }
  } else if (pp_truncate) {
    return can_create_read_write(policy, id, file);
  }

  return true;
}

auto AsIdAdapter(bool (ChildProcessSecurityPolicyImpl::*fn)(
    int,
    const base::FilePath&)) {
  return [fn](ChildProcessSecurityPolicyImpl* p, ChildProcessId id,
              const base::FilePath& f) { return (p->*fn)(id.value(), f); };
}

auto AsPathAdapter(
    bool (ChildProcessSecurityPolicyImpl::*fn)(ChildProcessId,
                                               const base::FilePath&)) {
  return [fn](ChildProcessSecurityPolicyImpl* p, ChildProcessId id,
              const base::FilePath& f) { return (p->*fn)(id, f); };
}

auto AsUrlAdapter(
    bool (ChildProcessSecurityPolicyImpl::*fn)(ChildProcessId,
                                               const storage::FileSystemURL&)) {
  return [fn](ChildProcessSecurityPolicyImpl* p, ChildProcessId id,
              const storage::FileSystemURL& u) { return (p->*fn)(id, u); };
}

}  // namespace

bool CanOpenWithPepperFlags(int pp_open_flags,
                            int child_id,
                            const base::FilePath& file) {
  return CanOpenFileWithPepperFlags(
      AsPathAdapter(&ChildProcessSecurityPolicyImpl::CanReadFile),
      AsIdAdapter(&ChildProcessSecurityPolicyImpl::CanCreateReadWriteFile),
      AsIdAdapter(&ChildProcessSecurityPolicyImpl::CanCreateReadWriteFile),
      AsIdAdapter(&ChildProcessSecurityPolicyImpl::CanCreateReadWriteFile),
      pp_open_flags, child_id, file);
}

bool CanOpenFileSystemURLWithPepperFlags(int pp_open_flags,
                                         int child_id,
                                         const storage::FileSystemURL& url) {
  return CanOpenFileWithPepperFlags(
      AsUrlAdapter(&ChildProcessSecurityPolicyImpl::CanReadFileSystemFile),
      AsUrlAdapter(&ChildProcessSecurityPolicyImpl::CanWriteFileSystemFile),
      AsUrlAdapter(&ChildProcessSecurityPolicyImpl::CanCreateFileSystemFile),
      AsUrlAdapter(
          &ChildProcessSecurityPolicyImpl::CanCreateReadWriteFileSystemFile),
      pp_open_flags, child_id, url);
}

}  // namespace content
