// Copyright 2012 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/views/controls/menu/menu_config.h"

#include <windows.h>  // Must come before other Windows system headers.

#include <Vssym32.h>

#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/classic/look.h"
#include "ui/gfx/system_fonts_win.h"

namespace views {

void MenuConfig::InitPlatform() {
  context_menu_font_list = font_list =
      gfx::FontList(gfx::win::GetSystemFont(gfx::win::SystemFont::kMenu));

  BOOL show_cues;
  show_mnemonics =
      (SystemParametersInfo(SPI_GETKEYBOARDCUES, 0, &show_cues, 0) &&
       show_cues == TRUE);

  SystemParametersInfo(SPI_GETMENUSHOWDELAY, 0, &show_delay, 0);
  separator_upper_height = 5;
  separator_lower_height = 7;

  if (classic::HasOldMenus()) {
    // Chrome 5's menus: square, 3 px of border around the items, and little
    // space between them. The numbers are the defaults in its menu_config.h.
    corner_radius = 0;
    auxiliary_corner_radius = 0;
    nonrounded_menu_vertical_border_size = 3;
    menu_horizontal_border_size = 3;
    submenu_horizontal_overlap = 3;
    separator_height = 6;
    separator_upper_height = 6;
    separator_lower_height = 6;
    item_horizontal_padding = 4;         // Chrome 5: item_left_margin
    item_horizontal_border_padding = 0;  // No space outside the items.
    use_outer_border = true;             // A grey line around the menu.
    arrow_size = 9;
    arrow_to_edge_padding = 5;
    always_reserve_check_region = true;
  }

  if (classic::HasFlatMenus()) {
    // Chrome 66's: square, with rows of 23 px that go from line to line.
    corner_radius = 0;
    auxiliary_corner_radius = 0;
    nonrounded_menu_vertical_border_size = 3;
    menu_horizontal_border_size = 1;  // The line. The highlight stops there.
    submenu_horizontal_overlap = 3;
    item_vertical_margin = 4;
    separator_height = 11;
    separator_upper_height = 6;
    separator_lower_height = 6;
    item_horizontal_padding = 12;
    item_horizontal_border_padding = 0;
    use_outer_border = true;
    arrow_size = 9;
    arrow_to_edge_padding = classic::Numbers().flat_menu_has_triangles ? 5 : 3;
    always_reserve_check_region = true;
  }

  use_bubble_border = corner_radius > 0;
}

}  // namespace views
