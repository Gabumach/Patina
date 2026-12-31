// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/classic/classic_era.h"

// A forgotten number is an error, not a silent 0.
#pragma clang diagnostic error "-Wmissing-designated-field-initializers"

namespace classic {

// Measured on Chromium 66.0.3359 for Windows, and from its source.
const EraNumbers kChrome66Numbers = {
    // Everything
    .dark_mode = false,

    // Tabs
    .tab_height = 29,
    .tab_width = 209,
    .tab_strip_indent = 4,
    .tab_overlap = 16,
    .tab_top_padding = 6,
    .tab_bottom_padding = 6,
    .tab_left_padding = 16,
    .tab_right_padding = 16,
    .tab_title_gap = 6,
    .tab_title_y = 0,
    .tab_icon_y = 1,
    .tab_shadow_height = 0,
    .has_drawn_tabs = true,
    .tab_close_button_size = 16,
    .new_tab_button_x = -5,
    .new_tab_button_y = 7,
    .space_above_tabs = 11,
    .tabs_above_screen = 0,
    .tab_hover_opacity = 33,
    .tab_hover_duration = 400,
    .tab_hover_light_opacity = 45,
    .tab_hover_light_radius = 25,
    .has_tab_hover_light_in_themes = true,
    .chosen_tab_opacity = 30,
    .chosen_tab_hover_opacity = 51,
    .glass_tab_opacity = 255,
    .has_tabs_for_drawn_frame = true,

    // It had none, so these are made up.
    .side_tabs_width = 200,
    .side_tabs_margin = 4,
    .side_tab_gap = 2,
    .side_tab_height = 30,
    .side_tab_corner_radius = 2,
    .side_tab_is_round_at_the_left = false,
    .side_tab_title_gap = 8,
    .side_tab_opacity = 0,
    .side_tab_hover_opacity = 45,
    .side_new_tab_is_first = false,
    .side_tabs_have_buttons = false,
    .side_tab_close_only_under_mouse = false,
    .side_tab_color = Rgb(242, 242, 242),
    .side_tab_text_color = Rgb(0, 0, 0),
    .side_tabs_background_color = 0,

    // Incognito
    .has_user_picture = false,
    .has_user_button = true,
    .user_button_is_round = true,
    .incognito_avatar_gap = -2,
    .incognito_avatar_top_maximized = 0,

    // Toolbar
    .toolbar_button_height = 28,
    .toolbar_top = 4,
    .toolbar_left = 4,
    .toolbar_bottom = 4,
    .toolbar_right = 4,
    .toolbar_button_gap = 0,
    .extension_buttons_gap = 0,
    .extension_buttons_have_lines = false,
    .extension_badge_top = 17,
    .extension_badge_text_size = 10.0f,
    .extension_badge_text_y = 9.0f,
    .extension_badge_text_is_extra_bold = true,
    .toolbar_menu_button_gap = 4,
    .toolbar_address_bar_gap = 4,

    // Address bar
    .address_bar_height = 28,
    .address_bar_vertical_margin = 1,
    .address_bar_edge_padding = 5,
    .address_bar_icon_y = 1,
    .address_bar_last_icon_x = 1,
    .address_bar_text_gap = 2,
    .address_bar_font_size = 14,
    .has_security_text = true,
    .suggestions_are_gray = true,
    .has_ask_button = false,

    // Bookmark bar
    .bookmark_button_height = 28,
    .bookmark_icon_gap = 12,
    .bookmark_names_fade = true,
    .bookmark_bar_left = 4,
    .bookmark_bar_right = 7,
    .bookmark_bar_top = 2,
    .has_short_bookmark_line = true,
    .bookmark_toolbar_overlap = 5,
    .has_apps_button = true,

    // Find bar
    .tab_audio_sign = 32,
    .tab_recording_sign = 32,
    .tab_loading_icon = 66,
    .find_bar_right_space = 8,
    .find_bar_toolbar_overlap = 1,
    .find_bar_count_offset = 1,
    .find_bar_is_box = true,
    .find_bar_text_width = 258,
    .find_bar_button_gap = 3,
    .find_bar_box_width = 340,
    .find_bar_box_height = 44,

    .download_bar_left_space = 4,
    .download_bar_gap = 0,
    .download_bar_right_space = 6,

    // Dialogs
    .dialog_button_side_margin = 16,
    .dialog_button_bottom_margin = 16,
    .dialog_title_has_http = false,
    .question_has_allow_once = false,
    .sign_in_names_realm = false,
    .dialog_margin = 16,
    .dialog_title_size = 15,
    .install_icon_on_the_right = false,
    .dialogs_are_flat = true,
    .default_button_is_blue = true,
    .devtools_version = 66,
    .sad_tab_style = 66,
    .bubble_corner_radius = 2,
    .bubble_arrow_height = 0,
    .star_bubble_has_arrow = false,
    .bubble_overlap = 4,
    .bubble_bottom_margin = 6,
    .installed_bubble_is_short = false,
    .download_shelf_has_button = true,
    .page_info_is_window = false,
    .page_info_is_list = false,
    .has_ripples = true,
    .focus_is_dotted = false,
    .toolbar_focus_inset = 0,
    .menu_button_focus_inset = 0,
    .tab_stops_at_address_icons = true,
    .bubble_style = 66,
    .page_info_width = 320,
    .task_manager_is_a_list = true,
    .task_manager_height = 230,
    .task_manager_button_gap = 5,
    .task_manager_says_page = false,
    .task_manager_shows_process_id = true,
    .about_is_window = false,
    .options_is_window = false,
    .hung_window_has_picture = false,
    .cookie_window_style = 47,

    // Info bars
    .info_bar_height = 40,
    .info_bar_no_icon_indent = 4,
    .info_bar_buttons_at_end = true,
    .info_bar_windows_buttons = false,
    .info_bar_button_text_color = Rgb(255, 255, 255),
    .has_info_bar_arrow = false,
    .asks_in_info_bars = false,
    .questions_have_whole_address = false,

    // What appears under the mouse
    .has_native_tooltips = true,
    .has_tab_preview = false,
    .tab_tooltip_only_if_cut = false,
    .has_close_tab_tooltip = false,

    // Notifications and PDF
    .notification_style = 66,
    .pdf_toolbar_style = 66,

    // Small things in the address bar and around the page
    .has_zoom_icon = true,
    .shows_blocked_text = true,
    .full_screen_message_style = 66,

    // Form controls in pages
    .windows_controls = false,
    .old_chrome_controls = true,
    .text_field_whole_pixels = false,

    // Players in pages
    .player_audio_height = 32,
    .player_time_format = 25,
    .player_time_min_width = 0,
    .player_hides_under_still_mouse = false,

    // Printing
    .has_print_preview = true,

    // Menus
    .has_old_menus = true,
    .menus_are_flat = true,
    .flat_menu_row_height = 24,
    .flat_menu_icon_row_height = 23,
    .flat_menu_has_triangles = true,
    .flat_menu_selected_color = Rgb(235, 235, 235),
    .flat_menu_selected_text_color = Rgb(0, 0, 0),
    .context_menu_has_shortcuts = true,
    .tab_menu_has_shortcuts = true,
    .context_menu_is_newer = true,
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
    .has_toolbar_shine = false,
    .theme_paints_behind_buttons = false,

    // Colors
    .find_bar_count_color = Rgb(77, 77, 77),
    .toolbar_color = Rgb(242, 242, 242),
    .toolbar_line_color = Rgb(182, 180, 182),
    .download_shelf_line_color = Rgb(182, 180, 182),
    .text_selection_color = Rgb(173, 214, 255),
    .text_selection_text_color = Rgb(0, 0, 0),
    .info_bar_warning_top_color = Rgb(242, 242, 242),
    .info_bar_warning_bottom_color = Rgb(242, 242, 242),
    .info_bar_notice_top_color = Rgb(242, 242, 242),
    .info_bar_notice_bottom_color = Rgb(242, 242, 242),
    .info_bar_permission_top_color = Rgb(242, 242, 242),
    .info_bar_permission_bottom_color = Rgb(242, 242, 242),
    .frame_color = Rgb(204, 204, 204),
    .frame_inactive_color = Rgb(245, 245, 245),
    .incognito_frame_color = Rgb(40, 43, 45),
    .incognito_frame_inactive_color = Rgb(56, 59, 61),
    .incognito_is_dark = true,
    .background_tab_text_color = Rgb(0, 0, 0),
    .bookmark_text_color = Rgb(0, 0, 0),
    .new_tab_bar_outline_color = Rgb(150, 150, 150),
    .new_tab_bar_is_box = false,
    .new_tab_bar_flat_color = Rgb(255, 255, 255),
    .new_tab_bar_flat_line_color = Rgb(223, 223, 223),
    .new_tab_bar_height = 40,
    .new_tab_bar_margin_x = 2,
    .new_tab_bar_margin_y = 6,
    .new_tab_bar_toolbar_overlap = 0,
    .secure_background_color = Rgb(255, 255, 255),
    .secure_scheme_color = Rgb(11, 128, 67),
    .insecure_scheme_color = Rgb(197, 57, 41),
    .insecure_slash_color = Rgb(197, 57, 41),
};

}  // namespace classic
