// Copyright 2022 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/bookmarks/bookmark_button_util.h"

#include "chrome/browser/ui/views/bookmarks/classic_bookmark_bar_parts.h"
#include "ui/views/controls/button/label_button_border.h"

namespace bookmark_button_util {

std::unique_ptr<views::LabelButtonBorder> CreateBookmarkButtonBorder() {
  // 156 originally: only empty space around the text, INSETS_BOOKMARKS_BAR_BUTTON
  // (the highlight was an "ink drop").
  return CreateClassicTextButtonBorder();
}

}  // namespace bookmark_button_util
