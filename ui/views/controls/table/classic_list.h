// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_VIEWS_CONTROLS_TABLE_CLASSIC_LIST_H_
#define UI_VIEWS_CONTROLS_TABLE_CLASSIC_LIST_H_

#include <vector>

#include "ui/gfx/geometry/size.h"
#include "ui/views/controls/table/table_view.h"

namespace gfx {
class Canvas;
class FontList;
}  // namespace gfx

namespace views {

// Paints a TableView like the list of Windows that Chrome 5 used, for
// TableStyle::windows_list. The sizes are from pictures of the real one.
namespace classic_list {

inline constexpr int kRowHeight = 19;
inline constexpr int kHeaderHeight = 24;
// Between the edge of a column and what's in it.
inline constexpr int kLeftPadding = 7;
inline constexpr int kRightPadding = 5;
// Between the icon and the text.
inline constexpr int kIconSpacing = 2;

void PaintHeader(gfx::Canvas* canvas,
                 const gfx::Size& size,
                 const std::vector<TableView::VisibleColumn>& columns,
                 const gfx::FontList& font_list,
                 const TableView::SortDescriptors& sort);

// The lines below a row and next to the last column. `line_below`: only the
// last row of a group has it.
void PaintRowLines(gfx::Canvas* canvas,
                   const gfx::Rect& row,
                   int columns_right,
                   bool line_below);

}  // namespace classic_list

}  // namespace views

#endif  // UI_VIEWS_CONTROLS_TABLE_CLASSIC_LIST_H_
