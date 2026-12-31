// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/classic/classic_era.h"

// A forgotten number is an error, not a silent 0.
#pragma clang diagnostic error "-Wmissing-designated-field-initializers"

namespace classic {

// Measured on Chrome 25.0.1364 for Windows. (In brackets: Chromium 156.)
const EraNumbers kChrome25Numbers = {
    // Everything
    .dark_mode = false,

    // Tabs
    .tab_height = 28,  // (34)
    .tab_width = 220,  // (256)
    .tab_strip_indent = -6,
    .tab_overlap = 26,        // (18)
    .tab_top_padding = 8,     // (6)
    .tab_bottom_padding = 4,  // (6)
    .tab_left_padding = 22,   // (20)
    .tab_right_padding = 20,  // (20)
    .tab_title_gap = 4,
    .tab_title_y = 1,
    .tab_icon_y = 0,
    .tab_shadow_height = 4,
    .has_drawn_tabs = false,
    .tab_close_button_size = 18,  // (16)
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

    // Gone by then. The ones of Chrome 14, the last version that had them.
    .side_tabs_width = 140,
    .side_tabs_margin = 3,
    .side_tab_gap = 2,
    .side_tab_height = 27,
    .side_tab_corner_radius = 4,
    .side_tab_is_round_at_the_left = false,
    .side_tab_title_gap = 5,
    .side_tab_opacity = 0,
    .side_tab_hover_opacity = 45,
    .side_new_tab_is_first = true,
    .side_tabs_have_buttons = false,
    .side_tab_close_only_under_mouse = false,
    .side_tab_color = Rgb(255, 255, 255),
    .side_tab_text_color = Rgb(0, 0, 0),
    .side_tabs_background_color = Rgb(209, 220, 248),

    // Incognito
    .has_user_picture = true,
    .has_user_button = false,
    .user_button_is_round = false,
    .incognito_avatar_gap = -2,
    .incognito_avatar_top_maximized = 0,

    // Toolbar
    .toolbar_button_height = 29,  // (34)
    .toolbar_top = 3,             // (6)
    .toolbar_left = 3,            // (6)
    .toolbar_bottom = 4,          // (6)
    .toolbar_right = 2,           // (6)
    .toolbar_button_gap = 0,      // (4)
    .extension_buttons_gap = 3,
    .extension_buttons_have_lines = false,
    .extension_badge_top = 17,
    .extension_badge_text_size = 10.0f,
    .extension_badge_text_y = 9.0f,
    .extension_badge_text_is_extra_bold = true,
    .toolbar_menu_button_gap = 3,
    .toolbar_address_bar_gap = 3,  // (11)

    // Address bar
    .address_bar_height = 29,
    .address_bar_vertical_margin = 3,
    .address_bar_edge_padding = 5,
    .address_bar_icon_y = 0,
    .address_bar_last_icon_x = 0,
    .address_bar_text_gap = 2,
    .address_bar_font_size = 15,  // (14)
    .has_security_text = false,
    .suggestions_are_gray = false,
    .has_ask_button = false,

    // Bookmark bar
    .bookmark_button_height = 24,  // (28)
    .bookmark_icon_gap = 5,
    .bookmark_names_fade = false,
    .bookmark_bar_left = 1,
    .bookmark_bar_right = 1,
    .bookmark_bar_top = 1,
    .has_short_bookmark_line = false,
    .bookmark_toolbar_overlap = 3,
    .has_apps_button = false,

    // Find bar
    // Chrome 5 and 25 had none. 27 was the first.
    .tab_audio_sign = 27,
    .tab_recording_sign = 25,
    .tab_loading_icon = 5,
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
    .dialog_button_side_margin = 13,
    .dialog_button_bottom_margin = 9,
    .dialog_title_has_http = false,
    .question_has_allow_once = false,
    .sign_in_names_realm = true,
    .dialog_margin = 13,
    .dialog_title_size = 15,
    .install_icon_on_the_right = true,
    .dialogs_are_flat = false,
    .default_button_is_blue = false,
    .devtools_version = 25,
    .sad_tab_style = 25,
    .bubble_corner_radius = 3,
    .bubble_arrow_height = 9,
    .star_bubble_has_arrow = true,
    .bubble_overlap = 6,
    .bubble_bottom_margin = 6,
    .installed_bubble_is_short = false,
    .download_shelf_has_button = false,
    .page_info_is_window = false,
    .page_info_is_list = false,
    .has_ripples = false,
    .focus_is_dotted = true,
    .toolbar_focus_inset = 0,
    .menu_button_focus_inset = 3,
    .tab_stops_at_address_icons = false,
    .bubble_style = 25,
    .page_info_width = 300,
    .task_manager_is_a_list = true,
    .task_manager_height = 230,
    .task_manager_button_gap = 5,
    .task_manager_says_page = false,
    .task_manager_shows_process_id = true,
    .about_is_window = false,
    .options_is_window = false,
    .hung_window_has_picture = true,
    .cookie_window_style = 25,

    // Info bars
    .info_bar_height = 36,
    .info_bar_no_icon_indent = 0,
    .info_bar_buttons_at_end = false,
    .info_bar_windows_buttons = false,
    .info_bar_button_text_color = Rgb(0, 0, 0),
    .has_info_bar_arrow = true,
    .asks_in_info_bars = true,
    .questions_have_whole_address = false,

    // What appears under the mouse
    .has_native_tooltips = true,
    .has_tab_preview = false,
    .tab_tooltip_only_if_cut = true,
    .has_close_tab_tooltip = false,

    // Notifications and PDF
    .notification_style = 25,
    .pdf_toolbar_style = 25,

    // Small things in the address bar and around the page
    .has_zoom_icon = true,
    .shows_blocked_text = true,
    .full_screen_message_style = 25,

    // Form controls in pages
    .windows_controls = true,
    .old_chrome_controls = false,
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
    .menus_are_flat = false,
    .flat_menu_row_height = 24,
    .flat_menu_icon_row_height = 24,
    .flat_menu_has_triangles = false,
    .flat_menu_selected_color = Rgb(235, 235, 235),
    .flat_menu_selected_text_color = Rgb(0, 0, 0),
    .context_menu_has_shortcuts = false,
    .tab_menu_has_shortcuts = true,
    .context_menu_is_newer = false,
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
    .new_tab_bar_is_box = true,
    .new_tab_bar_flat_color = Rgb(255, 255, 255),
    .new_tab_bar_flat_line_color = Rgb(223, 223, 223),
    .new_tab_bar_height = 57,
    .new_tab_bar_margin_x = 8,
    .new_tab_bar_margin_y = 12,
    .new_tab_bar_toolbar_overlap = 1,
    .secure_background_color = Rgb(255, 255, 255),
    .secure_scheme_color = Rgb(7, 149, 0),
    .insecure_scheme_color = Rgb(162, 0, 0),
    .insecure_slash_color = Rgb(162, 0, 0),
};

}  // namespace classic
