// Copyright 2012 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef IPC_IPC_MESSAGE_H_
#define IPC_IPC_MESSAGE_H_

#include <stddef.h>
#include <stdint.h>

#include "base/gtest_prod_util.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/scoped_refptr.h"
#include "base/pickle.h"
#include "build/build_config.h"
#include "ipc/ipc_message_support_export.h"

namespace mojo {
namespace internal {
struct UnmappedNativeStructSerializerImpl;
}
}  // namespace mojo

namespace IPC {

class MessageAttachmentSet;

// A message is essentially now nothing more than a pickle with an
// attachment set.
//
// PPAPI revival: upstream removed the routing/priority/sync/reply accessors at
// M150+ (commits 693bf376c1bde "Remove MSG_ROUTING_* constants from
// ipc_message.h" and fd85e13b46587 "Remove unused features of IPC::Message"),
// because the only remaining IPC layer is mojo. The vendored PPAPI code still
// drives the legacy routed/sync message protocol, so the accessors are restored
// here. The on-the-wire Header layout is unchanged: 159 kept the three fields
// as pad_routing/pad_type/pad_flags, they are simply renamed back.
class IPC_MESSAGE_SUPPORT_EXPORT Message : public base::Pickle {
 public:
  enum PriorityValue { PRIORITY_LOW = 1, PRIORITY_NORMAL, PRIORITY_HIGH };

  // Bit values used in the flags field.
  // Upper 24 bits of flags store a reference number, so this enum is limited to
  // 8 bits.
  enum {
    PRIORITY_MASK = 0x03,  // Low 2 bits of store the priority value.
    SYNC_BIT = 0x04,
    REPLY_BIT = 0x08,
    REPLY_ERROR_BIT = 0x10,
    UNBLOCK_BIT = 0x20,
  };

  Message();

  // Initialize a message with a user-defined type, priority value, and
  // destination WebView ID.
  Message(int32_t routing_id, uint32_t type, PriorityValue priority);

  // Initializes a message from a const block of data.  The data is not copied;
  // instead the data is merely referenced by this message.  Only const methods
  // should be used on the message when initialized this way.
  Message(const char* data, size_t data_len);

  Message(const Message& other);
  Message& operator=(const Message& other);

  ~Message() override;

  bool IsValid() const { return header_size() == sizeof(Header) && header(); }

  PriorityValue priority() const {
    return static_cast<PriorityValue>(header()->flags & PRIORITY_MASK);
  }

  // True if this is a synchronous message.
  void set_sync() { header()->flags |= SYNC_BIT; }
  bool is_sync() const { return (header()->flags & SYNC_BIT) != 0; }

  // Set this on a reply to a synchronous message.
  void set_reply() { header()->flags |= REPLY_BIT; }
  bool is_reply() const { return (header()->flags & REPLY_BIT) != 0; }

  // Set this on a reply to a synchronous message to indicate that no receiver
  // was found.
  void set_reply_error() { header()->flags |= REPLY_ERROR_BIT; }
  bool is_reply_error() const {
    return (header()->flags & REPLY_ERROR_BIT) != 0;
  }

  // Normally when a receiver gets a message and they're blocked on a
  // synchronous message Send, they buffer a message.  Setting this flag causes
  // the receiver to be unblocked and the message to be dispatched immediately.
  void set_unblock(bool unblock) {
    if (unblock) {
      header()->flags |= UNBLOCK_BIT;
    } else {
      header()->flags &= static_cast<uint32_t>(~UNBLOCK_BIT);
    }
  }
  bool should_unblock() const { return (header()->flags & UNBLOCK_BIT) != 0; }

  void set_dispatch_error() const { dispatch_error_ = true; }
  bool dispatch_error() const { return dispatch_error_; }

  uint32_t type() const { return header()->type; }

  int32_t routing_id() const { return header()->routing; }

  void set_routing_id(int32_t new_id) { header()->routing = new_id; }

  uint32_t flags() const { return header()->flags; }

  // Sets all the given header values. The message should be empty at this
  // call.
  void SetHeaderValues(int32_t routing, uint32_t type, uint32_t flags);

  // WriteAttachment appends |attachment| to the end of the set. It returns
  // false iff the set is full.
  bool WriteAttachment(
      scoped_refptr<base::Pickle::Attachment> attachment) override;
  // ReadAttachment parses an attachment given the parsing state |iter| and
  // writes it to |*attachment|. It returns true on success.
  bool ReadAttachment(
      base::PickleIterator* iter,
      scoped_refptr<base::Pickle::Attachment>* attachment) const override;
  // Returns true if there are any attachment in this message.
  bool HasAttachments() const override;

  // PPAPI revival: the legacy send/receive paths in MessagePipeReader need
  // direct access to the attachment set. In 142 that was reachable because
  // `Message` declared `friend class ChannelMojo`, and 159 no longer has that
  // class (its behaviour was folded into IPC::Channel). Narrow public accessor
  // instead of widening the existing protected one.
  MessageAttachmentSet* attachment_set_for_legacy_ipc() {
    return attachment_set();
  }

 protected:
  friend class Channel;
  friend class MessageReplyDeserializer;
  friend struct mojo::internal::UnmappedNativeStructSerializerImpl;

#pragma pack(push, 4)
  struct Header : base::Pickle::Header {
    int32_t routing;  // ID of the view that this message is destined for
    uint32_t type;    // specifies the user-defined message type
    uint32_t flags;   // specifies control flags for the message
#if BUILDFLAG(IS_POSIX) || BUILDFLAG(IS_FUCHSIA)
    uint16_t num_fds;
    uint16_t pad;
#endif
  };
#pragma pack(pop)

  Header* header() {
    return headerT<Header>();
  }
  const Header* header() const {
    return headerT<Header>();
  }

  // Ensure that a MessageAttachmentSet is allocated
  void EnsureMessageAttachmentSet();

  // Used internally to support IPC::Listener::OnBadMessageReceived.
  mutable bool dispatch_error_ = false;

  MessageAttachmentSet* attachment_set() {
    EnsureMessageAttachmentSet();
    return attachment_set_.get();
  }
  const MessageAttachmentSet* attachment_set() const {
    return attachment_set_.get();
  }

  // The set of file descriptors associated with this message.
  scoped_refptr<MessageAttachmentSet> attachment_set_;

  FRIEND_TEST_ALL_PREFIXES(IPCMessageTest, FindNext);
  FRIEND_TEST_ALL_PREFIXES(IPCMessageTest, FindNextOverflow);
};

//------------------------------------------------------------------------------

}  // namespace IPC

// PPAPI revival: restored together with the accessors above (see the comment on
// IPC::Message). Upstream deleted these at M150+.
enum SpecialRoutingIDs {
  // indicates that we don't have a routing ID yet.
  MSG_ROUTING_NONE = -2,

  // indicates a general message not sent to a particular tab.
  MSG_ROUTING_CONTROL = INT32_MAX,
};

#define IPC_REPLY_ID 0xFFFFFFF0    // Special message id for replies
#define IPC_LOGGING_ID 0xFFFFFFF1  // Special message id for logging

#endif  // IPC_IPC_MESSAGE_H_
