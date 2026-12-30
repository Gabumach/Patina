// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/classic_era/text_names.h"

#include <algorithm>
#include <iterator>

#include "ui/base/resource/allowlist.h"

namespace classic {

namespace {

struct TextId {
  std::string_view name;
  int id;
};
// Sorted by name.
constexpr TextId kTextIds[] = {
#include "chrome/browser/ui/classic_era/text_ids.inc"
};

}  // namespace

std::optional<int> FindTextId(std::string_view name) {
  const auto it = std::ranges::lower_bound(kTextIds, name, {}, &TextId::name);
  if (it == std::end(kTextIds) || it->name != name) {
    return std::nullopt;
  }
  return it->id;
}

}  // namespace classic
