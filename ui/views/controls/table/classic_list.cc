// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/views/controls/table/classic_list.h"

#include "cc/paint/paint_flags.h"
#include "third_party/skia/include/core/SkColor.h"
#include "third_party/skia/include/core/SkPathBuilder.h"
#include "ui/base/models/table_model.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/point.h"
#include "ui/gfx/geometry/rect.h"

namespace views::classic_list {

namespace {

constexpr SkColor kGridColor = SkColorSetRGB(0xD0, 0xD0, 0xD0);
constexpr SkColor kHeaderLineColor = SkColorSetRGB(0xD5, 0xD5, 0xD5);
constexpr SkColor kHeaderSeparatorColor = SkColorSetRGB(0xE6, 0xE7, 0xE9);
constexpr SkColor kHeaderTop = SkColorSetRGB(0xF7, 0xF8, 0xFA);
constexpr SkColor kHeaderBottom = SkColorSetRGB(0xF1, 0xF2, 0xF4);
constexpr SkColor kSortArrowColor = SkColorSetRGB(0x5C, 0x86, 0xA5);

int Alignment(ui::TableColumn::Alignment alignment) {
  switch (alignment) {
    case ui::TableColumn::LEFT:
      return gfx::Canvas::TEXT_ALIGN_LEFT;
    case ui::TableColumn::CENTER:
      return gfx::Canvas::TEXT_ALIGN_CENTER;
    case ui::TableColumn::RIGHT:
      return gfx::Canvas::TEXT_ALIGN_RIGHT;
  }
}

}  // namespace

void PaintHeader(gfx::Canvas* canvas,
                 const gfx::Size& size,
                 const std::vector<TableView::VisibleColumn>& columns,
                 const gfx::FontList& font_list,
                 const TableView::SortDescriptors& sort) {
  // White, and from the middle on a very light gray.
  const int line_y = size.height() - 1;
  const int middle = line_y * 10 / 23;
  canvas->FillRect(gfx::Rect(0, 0, size.width(), middle), SK_ColorWHITE);
  canvas->FillRect(gfx::Rect(0, middle, size.width(), line_y - middle),
                   kHeaderTop);
  canvas->FillRect(gfx::Rect(0, (middle + line_y) / 2, size.width(),
                             line_y - (middle + line_y) / 2),
                   kHeaderBottom);
  canvas->FillRect(gfx::Rect(0, line_y, size.width(), 1), kHeaderLineColor);

  for (const auto& column : columns) {
    const int right = column.x + column.width;
    canvas->FillRect(gfx::Rect(right - 1, 0, 1, line_y), kHeaderSeparatorColor);
    const gfx::Rect text(column.x + kLeftPadding, 0,
                         column.width - kLeftPadding - kRightPadding, line_y);
    if (text.width() > 0) {
      canvas->DrawStringRectWithFlags(column.column.title, font_list,
                                      SK_ColorBLACK, text,
                                      Alignment(column.column.alignment));
    }
    // Windows 7 has the arrow above the title.
    if (!sort.empty() && sort[0].column_id == column.column.id) {
      const float x = column.x + column.width / 2;
      const float tip = sort[0].ascending ? 2 : 6;
      const float base = sort[0].ascending ? 6 : 2;
      cc::PaintFlags flags;
      flags.setColor(kSortArrowColor);
      flags.setAntiAlias(true);
      canvas->DrawPath(SkPathBuilder()
                           .moveTo(x - 4, base)
                           .lineTo(x + 4, base)
                           .lineTo(x, tip)
                           .close()
                           .detach(),
                       flags);
    }
  }
}

void PaintRowLines(gfx::Canvas* canvas,
                   const gfx::Rect& row,
                   int columns_right,
                   bool line_below) {
  if (line_below) {
    canvas->FillRect(gfx::Rect(0, row.bottom() - 1, columns_right, 1),
                     kGridColor);
  }
  canvas->FillRect(gfx::Rect(columns_right - 1, row.y(), 1, row.height()),
                   kGridColor);
}

}  // namespace views::classic_list
