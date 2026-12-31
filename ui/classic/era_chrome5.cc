// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/classic/classic_era.h"

// A forgotten number is an error, not a silent 0.
#pragma clang diagnostic error "-Wmissing-designated-field-initializers"

namespace classic {

// Measured on Chrome 5.0.375 for Windows. (In brackets: Chromium 156.)
const EraNumbers kChrome5Numbers = {
    // Everything
    .dark_mode = false,

    // Tabs
    .tab_height = 26,  // (34)
    .tab_width = 210,  // (256)
    .tab_strip_indent = 0,
    .tab_overlap = 16,        // (18)
    .tab_top_padding = 6,     // (6)
    .tab_bottom_padding = 4,  // (6)
    .tab_left_padding = 16,   // (20)
    .tab_right_padding = 14,  // (20)
    .tab_title_gap = 4,
    .tab_title_y = 0,
    .tab_icon_y = 0,
    .tab_shadow_height = 2,
    .has_drawn_tabs = false,
    .tab_close_button_size = 12,  // (16)
    .new_tab_button_x = -5,
    .new_tab_button_y = 5,
    .space_above_tabs = 11,
    .tabs_above_screen = 1,
    // Chrome 5 had no light. It couldn't choose several tabs either, 25 could.
    .tab_hover_opacity = 33,
    .tab_hover_duration = 90,
    .tab_hover_light_opacity = 0,
    .tab_hover_light_radius = 33,
    .has_tab_hover_light_in_themes = false,
    .chosen_tab_opacity = 45,
    .chosen_tab_hover_opacity = 62,
    .glass_tab_opacity = 255,
    .has_tabs_for_drawn_frame = false,

    // Its own, behind --enable-vertical-tabs: side_tab_strip.cc, side_tab.cc.
    .side_tabs_width = 140,
    .side_tabs_margin = 3,
    .side_tab_gap = 2,
    .side_tab_height = 27,
    .side_tab_corner_radius = 5,
    .side_tab_is_round_at_the_left = true,
    .side_tab_title_gap = 4,
    .side_tab_opacity = 67,
    .side_tab_hover_opacity = 67,
    .side_new_tab_is_first = false,
    .side_tabs_have_buttons = false,
    .side_tab_close_only_under_mouse = true,
    .side_tab_color = Rgb(255, 255, 255),
    .side_tab_text_color = Rgb(0, 0, 0),
    .side_tabs_background_color = 0,

    // Incognito
    .has_user_picture = false,
    .has_user_button = false,
    .user_button_is_round = false,
    .incognito_avatar_gap = 2,
    .incognito_avatar_top_maximized = 1,

    // Toolbar
    .toolbar_button_height = 29,  // (34)
    .toolbar_top = 4,             // (6)
    .toolbar_left = 3,            // (6)
    .toolbar_bottom = 4,          // (6)
    .toolbar_right = 2,           // (6)
    .toolbar_button_gap = 4,      // (4)
    .extension_buttons_gap = 15,
    .extension_buttons_have_lines = true,
    .extension_badge_top = 18,
    .extension_badge_text_size = 10.0f,
    .extension_badge_text_y = 9.0f,
    .extension_badge_text_is_extra_bold = false,
    .toolbar_menu_button_gap = 0,
    .toolbar_address_bar_gap = 4,  // (11)

    // Address bar
    .address_bar_height = 29,
    .address_bar_vertical_margin = 2,
    .address_bar_edge_padding = 3,
    .address_bar_icon_y = 0,
    .address_bar_last_icon_x = 0,
    .address_bar_text_gap = 3,
    .address_bar_font_size = 15,  // (14)
    .has_security_text = false,
    .suggestions_are_gray = false,
    .has_ask_button = false,

    // Bookmark bar
    .bookmark_button_height = 26,  // (28)
    .bookmark_icon_gap = 5,
    .bookmark_names_fade = false,
    .bookmark_bar_left = 1,
    .bookmark_bar_right = 1,
    .bookmark_bar_top = 1,
    .has_short_bookmark_line = false,
    .bookmark_toolbar_overlap = 4,
    .has_apps_button = false,

    // Find bar
    // Chrome 5 and 25 had none. 27 was the first.
    .tab_audio_sign = 27,
    .tab_recording_sign = 25,
    .tab_loading_icon = 5,
    .find_bar_right_space = 3,
    .find_bar_toolbar_overlap = 0,
    .find_bar_count_offset = 0,
    .find_bar_is_box = false,
    .find_bar_text_width = 258,
    .find_bar_button_gap = 3,
    .find_bar_box_width = 340,
    .find_bar_box_height = 44,

    .download_bar_left_space = 2,
    .download_bar_gap = 10,
    .download_bar_right_space = 10,

    // Dialogs
    .dialog_button_side_margin = 7,
    .dialog_button_bottom_margin = 6,
    .dialog_title_has_http = true,
    .question_has_allow_once = false,
    .sign_in_names_realm = true,
    .dialog_margin = 13,
    .dialog_title_size = 15,
    .install_icon_on_the_right = false,
    .dialogs_are_flat = false,
    .default_button_is_blue = false,
    .devtools_version = 5,
    .sad_tab_style = 5,
    .bubble_corner_radius = 4,
    .bubble_arrow_height = 7,
    .star_bubble_has_arrow = true,
    .bubble_overlap = 10,
    .bubble_bottom_margin = 9,
    .installed_bubble_is_short = true,
    .download_shelf_has_button = false,
    .page_info_is_window = true,
    .page_info_is_list = false,
    .has_ripples = false,
    .focus_is_dotted = true,
    .toolbar_focus_inset = 0,
    .menu_button_focus_inset = 0,
    .tab_stops_at_address_icons = false,
    .bubble_style = 5,
    .page_info_width = 300,
    .task_manager_is_a_list = true,
    .task_manager_height = 233,
    .task_manager_button_gap = 7,
    .task_manager_says_page = true,
    .task_manager_shows_process_id = false,
    .about_is_window = true,
    .options_is_window = true,
    .hung_window_has_picture = true,
    .cookie_window_style = 25,  // Chrome 5.0 had none.

    // Info bars
    .info_bar_height = 36,
    .info_bar_no_icon_indent = 6,
    .info_bar_buttons_at_end = true,
    .info_bar_windows_buttons = true,
    .info_bar_button_text_color = Rgb(0, 0, 0),
    .has_info_bar_arrow = false,
    .asks_in_info_bars = true,
    .questions_have_whole_address = true,

    // What appears under the mouse
    .has_native_tooltips = true,
    .has_tab_preview = false,
    .tab_tooltip_only_if_cut = true,
    .has_close_tab_tooltip = true,

    // Notifications and PDF
    .notification_style = 5,
    .pdf_toolbar_style = 25,

    // Small things in the address bar and around the page
    .has_zoom_icon = false,
    .shows_blocked_text = false,
    .full_screen_message_style = 5,

    // Form controls in pages
    .windows_controls = true,
    .old_chrome_controls = false,
    .text_field_whole_pixels = true,

    // Players in pages
    .player_audio_height = 32,
    .player_time_format = 5,
    .player_time_min_width = 239,  // minWidthToDisplayTimeDisplays
    .player_hides_under_still_mouse = false,

    // Printing
    .has_print_preview = false,

    // Menus
    .has_old_menus = true,
    .menus_are_flat = false,
    .flat_menu_row_height = 24,
    .flat_menu_icon_row_height = 24,
    .flat_menu_has_triangles = false,
    .flat_menu_selected_color = Rgb(235, 235, 235),
    .flat_menu_selected_text_color = Rgb(0, 0, 0),
    .context_menu_has_shortcuts = false,
    .tab_menu_has_shortcuts = false,
    .context_menu_is_newer = false,
    .main_menu_is_native = true,
    .menu_line_height = 8,
    .menu_space_after_text = 34,
    .menu_space_before_shortcut = 0,
    .menu_space_at_end = 17,
    .menu_shortcut_color = Rgb(0, 0, 0),

    // What the toolbar has
    .has_go_button = true,
    .has_page_menu = true,
    .star_inside_address_bar = false,
    .icon_before_address = false,
    .hides_http = false,
    .has_type_to_search_hint = true,
    .has_filled_new_tab_button = false,
    .has_toolbar_shine = false,
    .theme_paints_behind_buttons = true,

    // Colors
    .find_bar_count_color = Rgb(178, 178, 178),
    .toolbar_color = Rgb(210, 225, 246),
    .toolbar_line_color = Rgb(182, 186, 192),
    .download_shelf_line_color = Rgb(214, 214, 214),
    .text_selection_color = Rgb(51, 153, 255),
    .text_selection_text_color = Rgb(255, 255, 255),
    .info_bar_warning_top_color = Rgb(255, 242, 183),
    .info_bar_warning_bottom_color = Rgb(250, 230, 145),
    .info_bar_notice_top_color = Rgb(255, 242, 183),
    .info_bar_notice_bottom_color = Rgb(250, 230, 145),
    .info_bar_permission_top_color = Rgb(170, 214, 112),
    .info_bar_permission_bottom_color = Rgb(146, 205, 114),
    .frame_color = Rgb(77, 139, 217),
    .frame_inactive_color = Rgb(152, 188, 233),
    .incognito_frame_color = Rgb(83, 106, 139),
    .incognito_frame_inactive_color = Rgb(126, 139, 156),
    .incognito_is_dark = false,
    .background_tab_text_color = Rgb(64, 64, 64),
    .bookmark_text_color = Rgb(18, 50, 114),
    .new_tab_bar_outline_color = Rgb(75, 140, 220),
    .new_tab_bar_is_box = true,
    .new_tab_bar_flat_color = Rgb(255, 255, 255),
    .new_tab_bar_flat_line_color = Rgb(223, 223, 223),
    .new_tab_bar_height = 57,
    .new_tab_bar_margin_x = 8,
    .new_tab_bar_margin_y = 12,
    .new_tab_bar_toolbar_overlap = 0,
    .secure_background_color = Rgb(255, 245, 195),
    .secure_scheme_color = Rgb(0, 150, 20),
    .insecure_scheme_color = Rgb(200, 0, 0),
    .insecure_slash_color = Rgb(210, 0, 0),
};

}  // namespace classic
