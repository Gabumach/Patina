// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/classic/classic_era.h"

// A forgotten number is an error, not a silent 0.
#pragma clang diagnostic error "-Wmissing-designated-field-initializers"

namespace classic {

// Measured on Chrome 47.0.2526 for Windows. (In brackets: Chrome 25, if it was
// different there.)
const EraNumbers kChrome47Numbers = {
    // Everything
    .dark_mode = false,

    // Tabs
    .tab_height = 28,
    .tab_width = 219,  // (220)
    .tab_strip_indent = -6,
    .tab_overlap = 26,
    .tab_top_padding = 8,
    .tab_bottom_padding = 4,
    .tab_left_padding = 22,
    .tab_right_padding = 18,  // (20)
    .tab_title_gap = 4,
    .tab_title_y = 1,
    .tab_icon_y = 0,
    .tab_shadow_height = 4,
    .has_drawn_tabs = false,
    .tab_close_button_size = 16,  // (18)
    .new_tab_button_x = -11,
    .new_tab_button_y = 7,
    .space_above_tabs = 9,
    .tabs_above_screen = 3,
    .tab_hover_opacity = 33,
    .tab_hover_duration = 400,
    .tab_hover_light_opacity = 50,
    .tab_hover_light_radius = 33,
    .has_tab_hover_light_in_themes = false,
    .chosen_tab_opacity = 45,
    .chosen_tab_hover_opacity = 62,
    .glass_tab_opacity = 200,
    .has_tabs_for_drawn_frame = true,

    // It had none, so these are made up.
    .side_tabs_width = 180,
    .side_tabs_margin = 4,
    .side_tab_gap = 2,
    .side_tab_height = 28,
    .side_tab_corner_radius = 3,
    .side_tab_is_round_at_the_left = false,
    .side_tab_title_gap = 6,
    .side_tab_opacity = 45,
    .side_tab_hover_opacity = 70,
    .side_new_tab_is_first = false,
    .side_tabs_have_buttons = false,
    .side_tab_close_only_under_mouse = false,
    .side_tab_color = Rgb(242, 242, 242),
    .side_tab_text_color = Rgb(0, 0, 0),
    .side_tabs_background_color = 0,

    // Incognito
    .has_user_picture = false,  // (true)
    .has_user_button = true,    // (false)
    .user_button_is_round = false,
    .incognito_avatar_gap = -2,
    .incognito_avatar_top_maximized = 0,

    // Toolbar
    .toolbar_button_height = 29,
    .toolbar_top = 3,
    .toolbar_left = 3,
    .toolbar_bottom = 4,
    .toolbar_right = 2,
    .toolbar_button_gap = 0,
    .extension_buttons_gap = 3,
    .extension_buttons_have_lines = false,
    .extension_badge_top = 17,
    .extension_badge_text_size = 10.0f,
    .extension_badge_text_y = 9.0f,
    .extension_badge_text_is_extra_bold = true,
    .toolbar_menu_button_gap = 0,  // (3)
    .toolbar_address_bar_gap = 3,

    // Address bar
    .address_bar_height = 29,
    .address_bar_vertical_margin = 2,  // (3)
    .address_bar_edge_padding = 5,
    .address_bar_icon_y = 0,
    .address_bar_last_icon_x = 0,
    .address_bar_text_gap = 2,
    .address_bar_font_size = 16,  // (15)
    .has_security_text = false,
    .suggestions_are_gray = false,
    .has_ask_button = false,

    // Bookmark bar
    .bookmark_button_height = 24,
    .bookmark_icon_gap = 5,
    .bookmark_names_fade = false,
    .bookmark_bar_left = 1,
    .bookmark_bar_right = 1,
    .bookmark_bar_top = 1,
    .has_short_bookmark_line = false,
    .bookmark_toolbar_overlap = 3,
    .has_apps_button = true,  // (false)

    // Find bar
    .tab_audio_sign = 32,      // (27)
    .tab_recording_sign = 32,  // (25)
    .tab_loading_icon = 47,
    .find_bar_right_space = 0,
    .find_bar_toolbar_overlap = 1,
    .find_bar_count_offset = 1,
    .find_bar_is_box = false,
    .find_bar_text_width = 258,
    .find_bar_button_gap = 3,
    .find_bar_box_width = 340,
    .find_bar_box_height = 44,

    .download_bar_left_space = 2,
    .download_bar_gap = 10,
    .download_bar_right_space = 10,

    // Dialogs
    .dialog_button_side_margin = 20,    // (13)
    .dialog_button_bottom_margin = 20,  // (9)
    .dialog_title_has_http = false,
    .question_has_allow_once = false,
    .sign_in_names_realm = true,
    .dialog_margin = 20,
    .dialog_title_size = 15,
    .install_icon_on_the_right = true,
    .dialogs_are_flat = true,  // (false)
    .default_button_is_blue = false,
    .devtools_version = 66,  // (25)
    .sad_tab_style = 47,
    .bubble_corner_radius = 2,  // (3)
    .bubble_arrow_height = 6,   // (9)
    .star_bubble_has_arrow = false,
    .bubble_overlap = 8,  // (6)
    .bubble_bottom_margin = 6,
    .installed_bubble_is_short = false,
    .download_shelf_has_button = false,
    .page_info_is_window = false,
    .page_info_is_list = false,
    .has_ripples = false,
    .focus_is_dotted = true,
    .toolbar_focus_inset = 3,
    .menu_button_focus_inset = 3,
    .tab_stops_at_address_icons = false,
    .bubble_style = 47,
    .page_info_width = 300,
    .task_manager_is_a_list = true,
    .task_manager_height = 230,
    .task_manager_button_gap = 5,
    .task_manager_says_page = false,
    .task_manager_shows_process_id = true,
    .about_is_window = false,
    .options_is_window = false,
    .hung_window_has_picture = true,
    .cookie_window_style = 47,

    // Info bars
    .info_bar_height = 36,
    .info_bar_no_icon_indent = 0,
    .info_bar_buttons_at_end = false,
    .info_bar_windows_buttons = false,
    .info_bar_button_text_color = Rgb(0, 0, 0),
    .has_info_bar_arrow = true,
    .asks_in_info_bars = false,  // (true)
    .questions_have_whole_address = false,

    // What appears under the mouse
    .has_native_tooltips = true,
    .has_tab_preview = false,
    .tab_tooltip_only_if_cut = false,
    .has_close_tab_tooltip = false,

    // Notifications and PDF
    .notification_style = 47,
    .pdf_toolbar_style = 47,

    // Small things in the address bar and around the page
    .has_zoom_icon = true,
    .shows_blocked_text = true,
    .full_screen_message_style = 47,

    // Form controls in pages
    .windows_controls = false,    // (true)
    .old_chrome_controls = true,  // (false)
    .text_field_whole_pixels = false,

    // Players in pages
    .player_audio_height = 30,
    .player_time_format = 25,
    .player_time_min_width = 0,
    .player_hides_under_still_mouse = false,

    // Printing
    .has_print_preview = true,

    // Menus
    .has_old_menus = true,
    .menus_are_flat = true,  // (false)
    .flat_menu_row_height = 24,
    .flat_menu_icon_row_height = 23,
    .flat_menu_has_triangles = true,  // (false)
    .flat_menu_selected_color = Rgb(66, 129, 244),
    .flat_menu_selected_text_color = Rgb(255, 255, 255),
    .context_menu_has_shortcuts = true,  // (false)
    .tab_menu_has_shortcuts = true,
    .context_menu_is_newer = true,  // (false)
    .main_menu_is_native = false,
    .menu_line_height = 6,
    .menu_space_after_text = 10,
    .menu_space_before_shortcut = 10,
    .menu_space_at_end = 23,
    .menu_shortcut_color = Rgb(109, 109, 109),

    // What the toolbar has
    .has_go_button = false,
    .has_page_menu = false,
    .star_inside_address_bar = true,
    .icon_before_address = true,
    .hides_http = true,
    .has_type_to_search_hint = false,
    .has_filled_new_tab_button = true,
    .has_toolbar_shine = true,
    .theme_paints_behind_buttons = false,

    // Colors
    .find_bar_count_color = Rgb(77, 77, 77),
    .toolbar_color = Rgb(223, 223, 223),
    .toolbar_line_color = Rgb(170, 170, 171),
    .download_shelf_line_color = Rgb(214, 214, 214),
    .text_selection_color = Rgb(136, 195, 255),
    .text_selection_text_color = Rgb(0, 0, 0),
    .info_bar_warning_top_color = Rgb(255, 242, 183),
    .info_bar_warning_bottom_color = Rgb(250, 230, 145),
    .info_bar_notice_top_color = Rgb(237, 237, 237),
    .info_bar_notice_bottom_color = Rgb(217, 217, 217),
    .info_bar_permission_top_color = Rgb(237, 237, 237),
    .info_bar_permission_bottom_color = Rgb(217, 217, 217),
    .frame_color = Rgb(66, 116, 201),
    .frame_inactive_color = Rgb(161, 182, 228),
    .incognito_frame_color = Rgb(83, 106, 139),
    .incognito_frame_inactive_color = Rgb(126, 139, 156),
    .incognito_is_dark = false,
    .background_tab_text_color = Rgb(64, 64, 64),
    .bookmark_text_color = Rgb(0, 0, 0),
    .new_tab_bar_outline_color = Rgb(150, 150, 150),
    .new_tab_bar_is_box = false,
    .new_tab_bar_flat_color = Rgb(241, 241, 241),
    .new_tab_bar_flat_line_color = Rgb(206, 206, 206),
    .new_tab_bar_height = 40,
    .new_tab_bar_margin_x = 2,
    .new_tab_bar_margin_y = 6,
    .new_tab_bar_toolbar_overlap = 1,
    .secure_background_color = Rgb(255, 255, 255),
    .secure_scheme_color = Rgb(7, 149, 0),
    .insecure_scheme_color = Rgb(162, 0, 0),
    .insecure_slash_color = Rgb(162, 0, 0),
};

}  // namespace classic
