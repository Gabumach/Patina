// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_CLASSIC_ERA_NUMBERS_H_
#define UI_CLASSIC_ERA_NUMBERS_H_

#include <stdint.h>

namespace classic {

// A color from its red, green and blue (0-255). The same number as Chromium's
// SkColor, so you can use it as one.
constexpr uint32_t Rgb(uint32_t red, uint32_t green, uint32_t blue) {
  return 0xFF000000 | red << 16 | green << 8 | blue;
}

// What differs from era to era and is just a number, a yes or no, or a color.
// Every era fills in one of these: era_chrome5.cc, era_chrome25.cc,
// era_chrome66.cc.
//
// To add one: put it here, give it a value in *each* era_*.cc, and use it with
// classic::Numbers().your_number. An era.json can set it by that name. Nothing
// has a default value on purpose: an era that forgets a number doesn't compile.
struct EraNumbers {
  // ---- Everything
  // If Windows' dark mode and Chrome's own dark setting count. If not, the
  // browser is always light and pages are told that light is wanted. Old
  // Chromes had no dark pictures, see "Dark mode" in classic/README.md.
  bool dark_mode;

  // ---- Tabs
  // The part of a tab that sticks out above the toolbar.
  int tab_height;
  // A tab with enough space, slanted sides included.
  int tab_width;
  // Where the first tab starts. Negative is left of the toolbar.
  int tab_strip_indent;
  // How far a tab reaches under the next one.
  int tab_overlap;
  // From the edges of a tab to its icon and its close button.
  int tab_top_padding;
  int tab_bottom_padding;
  int tab_left_padding;
  int tab_right_padding;
  // Between the icon and the title.
  int tab_title_gap;
  // How much lower the title is than the middle of the tab.
  int tab_title_y;
  // And the same for the icon.
  int tab_icon_y;
  // The rows at the top of the tab pictures that are only shadow.
  int tab_shadow_height;
  // Tabs and the line under them are drawn as shapes, sharp at any scale, like
  // Chrome 53 to 68 did. If not, they're made of pictures.
  bool has_drawn_tabs;
  int tab_close_button_size;
  // The new tab button, from the last tab's end and from the top of the tabs.
  int new_tab_button_x;
  int new_tab_button_y;
  // The empty frame above the tabs, not counting Windows' own border.
  int space_above_tabs;
  // How much of the tabs is above the screen in a maximized window: the rows
  // that are only shadow, so that the tabs touch the edge.
  int tabs_above_screen;
  // The mouse over a background tab: how much it looks like the selected one,
  // in percent, and how long that takes in milliseconds.
  int tab_hover_opacity;
  int tab_hover_duration;
  // The light under the mouse on that tab: how strong in the middle, in percent
  // (0: none), and how far it reaches, in percent of the tab's width.
  int tab_hover_light_opacity;
  int tab_hover_light_radius;
  // Also if a theme has a picture for background tabs.
  bool has_tab_hover_light_in_themes;
  // The same for tabs chosen with Ctrl or Shift, without and with the mouse.
  int chosen_tab_opacity;
  int chosen_tab_hover_opacity;
  // How solid background tabs and the new tab button are on glass, 0-255.
  int glass_tab_opacity;
  // Background tabs have a picture of their own when the frame isn't glass but
  // drawn by us. Or they always use the one for glass.
  bool has_tabs_for_drawn_frame;

  // ---- Tabs at the side: right-click the frame, "Show tabs on the side"
  // How wide they are until you drag their edge.
  int side_tabs_width;
  // The empty space around all of them, and between two.
  int side_tabs_margin;
  int side_tab_gap;
  int side_tab_height;
  int side_tab_corner_radius;
  // Only the corners at the left are round.
  bool side_tab_is_round_at_the_left;
  // Between the icon and the title.
  int side_tab_title_gap;
  // How solid the color of a background tab is, in percent, and under the
  // mouse.
  int side_tab_opacity;
  int side_tab_hover_opacity;
  // The row "New Tab" is above the tabs, not below them.
  bool side_new_tab_is_first;
  // Today's buttons above them: to make them narrow, and to search tabs. You
  // can also make them narrow by dragging their edge.
  bool side_tabs_have_buttons;
  // The x on a side tab is only there while the mouse is over the tab.
  bool side_tab_close_only_under_mouse;
  // These don't count with a theme.
  uint32_t side_tab_color;
  uint32_t side_tab_text_color;
  // Behind the tabs. 0: the window's frame.
  uint32_t side_tabs_background_color;

  // ---- Incognito's spy and the user's picture, left of the tabs
  // With more than one user, windows have a picture of theirs.
  bool has_user_picture;
  // Or a button next to the minimize button instead, with a figure or a name.
  bool has_user_button;
  // A round figure without a box around it, if there are no other users.
  bool user_button_is_round;
  // Between the spy and the first tab. Negative is under the tab.
  int incognito_avatar_gap;
  // The empty rows above it in a maximized window, where it's cut to fit.
  int incognito_avatar_top_maximized;

  // ---- Toolbar
  // The height of the toolbar's button pictures.
  int toolbar_button_height;
  // The space around everything on the toolbar.
  int toolbar_top;
  int toolbar_left;
  int toolbar_bottom;
  int toolbar_right;
  // Before the reload and home buttons.
  int toolbar_button_gap;
  // Before the first of the extensions' buttons. You can drag it, to hide some.
  int extension_buttons_gap;
  // The grip there has a picture, and there is a line after the buttons.
  bool extension_buttons_have_lines;
  // The small text on such a button: its box from the top, the size of the
  // letters, and the line they stand on in the box.
  int extension_badge_top;
  float extension_badge_text_size;
  float extension_badge_text_y;
  bool extension_badge_text_is_extra_bold;
  // Before the page menu or, without one, the main menu.
  int toolbar_menu_button_gap;
  // Before the address bar (or the star, if that comes first).
  int toolbar_address_bar_gap;

  // ---- Address bar
  int address_bar_height;
  // From the edges of the bar to what's in it.
  int address_bar_vertical_margin;
  int address_bar_edge_padding;
  // How much lower the icons are than the middle of the bar, and how much
  // further out the last one is.
  int address_bar_icon_y;
  int address_bar_last_icon_x;
  // Between the text and the icons next to it.
  int address_bar_text_gap;
  // The size of the letters, in pixels.
  int address_bar_font_size;
  // "Secure" next to the lock and "Chromium" on Chromium's own pages, with a
  // line after it. If not, only the company names some certificates have.
  bool has_security_text;
  // The list of suggestions: a gray line for the chosen one, and blue
  // addresses. If not: Windows' colors, and green ones.
  bool suggestions_are_gray;
  // Google's buttons for questions about a page: "Ask" (Lens) and "AI Mode".
  bool has_ask_button;

  // ---- Bookmark bar
  int bookmark_button_height;
  // Between the icon and the name.
  int bookmark_icon_gap;
  // Names that are too long fade out. If not, they end with "...".
  bool bookmark_names_fade;
  // Before the first button and after the last one.
  int bookmark_bar_left;
  int bookmark_bar_right;
  // Above the buttons.
  int bookmark_bar_top;
  // The line before "Other bookmarks": short and gray, or one that fades out
  // at both ends.
  bool has_short_bookmark_line;
  // How far the bar reaches over the bottom of the toolbar.
  int bookmark_toolbar_overlap;
  // "Apps" in front of the bookmarks. Right-click the bar to hide it.
  bool has_apps_button;

  // How a tab shows that it plays sound, by the Chrome version that did it so:
  // 27: moving bars over its whole icon.
  // 30: small bars in the icon's corner.
  // 32: a speaker at the tab's end.
  // A click on the bars or the speaker mutes.
  int tab_audio_sign;
  // How the browser shows that a page uses the microphone or the camera, by the
  // Chrome version that did it so:
  // 25: a red dot comes and goes on the tab's icon, and there's a sign next to
  //     Windows' clock. A tab that is being captured has a projector screen.
  // 32: a sign at the tab's end, and a camera at the end of the address bar.
  int tab_recording_sign;
  // What turns while a page loads:
  // 5: pictures, IDR_CLASSIC_THROBBER and IDR_CLASSIC_THROBBER_WAITING. Square
  //    ones next to each other, 30 milliseconds each, as many as you like.
  // 47: an arc that grows and shrinks. 66: the same in the toolbar icons'
  // shade. 0: today's, around the page's icon.
  int tab_loading_icon;

  // ---- Find bar
  // From the page's scroll bar to the find bar, in a window that isn't
  // maximized.
  int find_bar_right_space;
  // How much of the toolbar's bottom edge it covers.
  int find_bar_toolbar_overlap;
  // How far "1 of 5" is moved down. The typed text always is by 1.
  int find_bar_count_offset;
  // Chrome 66: a white box with a shadow, instead of a part of the toolbar.
  bool find_bar_is_box;
  // The text field and the space before the close button. Not for the box.
  // "About 300px" for the text and the number in it, as 43 letters: in the font
  // of Chrome 5's time that was 258.
  int find_bar_text_width;
  int find_bar_button_gap;
  // The size of that box, without its shadow.
  int find_bar_box_width;
  int find_bar_box_height;

  // ---- Download bar
  // From the window's left edge to the first download, between two of them, and
  // from the close button to the right edge.
  int download_bar_left_space;
  int download_bar_gap;
  int download_bar_right_space;

  // Dialogs: the free space beside and below their buttons.
  int dialog_button_side_margin;
  int dialog_button_bottom_margin;
  // "The page at http://www.google.com/ says:", or without the "http://".
  bool dialog_title_has_http;
  // "Allow this time" in the window that asks for the microphone, your place
  // and so on, and a picture of the camera.
  bool question_has_allow_once;
  // The window for a user name and a password has a sentence with the server's
  // own name for it, and the fields are moved in.
  bool sign_in_names_realm;
  // The free space at the sides of dialogs and bubbles, and above their title.
  int dialog_margin;
  // The size of their title.
  int dialog_title_size;
  // The window that asks if you want an extension: Chrome 25 has the icon on
  // the right.
  bool install_icon_on_the_right;
  // Dialogs are white and drawn by us, with flat buttons and text fields. If
  // not, they're windows with Windows' own buttons.
  bool dialogs_are_flat;
  // In those: the button for the Enter key is blue. If not, its text is bold.
  bool default_button_is_blue;
  // Which old developer tools: 66 is classic/devtools/66. 0: today's.
  // #classic-devtools in chrome://flags wins.
  int devtools_version;
  // A crashed page. 5: white on dark blue, everything in the middle. 25: also a
  // "Reload" button, and violet if the page was killed. 47: gray on the color
  // of dialogs, from the left. 66: the same with less space.
  int sad_tab_style;

  // ---- Bubbles
  int bubble_corner_radius;
  // From the inside of the bubble to the tip of its arrow.
  int bubble_arrow_height;
  // Bubbles that belong to a window's own button (the star) have no arrow.
  bool star_bubble_has_arrow;
  // How much of what it points at the picture of the arrow covers. Most of
  // that is empty.
  int bubble_overlap;

  // Under the text in a bubble. It's 6 at the other sides.
  int bubble_bottom_margin;
  // "X is now installed", without how to use it.
  bool installed_bubble_is_short;
  // "Show all" in the download bar is a button instead of a link.
  bool download_shelf_has_button;

  // Page info: a window, "Security Information", or a bubble with two tabs.
  bool page_info_is_window;
  // Page info: no tabs, only who it is, the connection and the visits.
  bool page_info_is_list;
  // A ripple when a button is clicked, see ui/views/controls/classic_ripple.h.
  bool has_ripples;
  // Dots around the button or link that has the keyboard focus, not a blue
  // ring.
  bool focus_is_dotted;
  // How far inside the edge they are, on buttons in the toolbar.
  int toolbar_focus_inset;
  int menu_button_focus_inset;
  // Tab stops at the page icon (unless it's a new tab or you're typing) and at
  // the other icons in the address bar.
  bool tab_stops_at_address_icons;
  // Whose bubbles about a page they are: 25, 47 or 66. Page info, blocked
  // pop-ups and saving a password. (5: like 25.)
  int bubble_style;
  // The bubble about a page, from the icon in the address bar. Chrome 25 and
  // 47: only the least, the permissions can need more.
  int page_info_width;

  // The task manager. A list of Windows, without 156's tabs and search.
  bool task_manager_is_a_list;
  // Of the list, with what is around it.
  int task_manager_height;
  // Between the list and the button.
  int task_manager_button_gap;
  // "Page" above the first column, not "Task".
  bool task_manager_says_page;
  // Until you choose the columns yourself.
  bool task_manager_shows_process_id;
  // "About" in the menu opens a small window. If not: chrome://help.
  bool about_is_window;
  // "Options" in the menu opens a window with three tabs. If not:
  // chrome://settings.
  bool options_is_window;

  // Pages that hang: a window with a frozen folder, "Wait" and "Kill pages". If
  // not: today's.
  bool hung_window_has_picture;
  // The cookies of a page, from page info or the icon in the address bar.
  // 25: two tabs, a tree and what's in a cookie. 47: also a button to remove
  // them. 0: today's list of sites.
  int cookie_window_style;

  // ---- Info bars, the bars between the toolbar and a page
  int info_bar_height;
  // How much further right the text of a bar without an icon starts.
  int info_bar_no_icon_indent;
  // The buttons at the right end of the bar and the link after the text, or the
  // other way around.
  bool info_bar_buttons_at_end;
  // Buttons like Windows draws them, or the infobarbutton pictures.
  bool info_bar_windows_buttons;
  // What's written on the infobarbutton pictures.
  uint32_t info_bar_button_text_color;
  // The small arrow that points at the icon in the address bar.
  bool has_info_bar_arrow;
  // May a page know where you are, save the password and so on are asked in a
  // bar. If not: in Chromium's own bubbles.
  bool asks_in_info_bars;
  // "http://example.com/ wants to track your physical location", not
  // "example.com wants to use your computer's location."
  bool questions_have_whole_address;

  // ---- What appears under the mouse
  // Tooltips as Windows draws them. #classic-tooltips in chrome://flags wins.
  bool has_native_tooltips;
  // The card with a picture of the page under a tab. If not, a tooltip with the
  // title. #classic-tab-preview in chrome://flags wins.
  bool has_tab_preview;
  // That tooltip only appears if the title doesn't fit on the tab.
  bool tab_tooltip_only_if_cut;
  // "Close" on the X of a tab.
  bool has_close_tab_tooltip;

  // ---- Notifications and PDF
  // The popups of sites and extensions. #classic-notifications in
  // chrome://flags wins.
  // 5: a blue bar with "Options" and "Dismiss" under them. 25: a gray bar over
  // them. 47: a white card with a small icon. 66: the same with a big icon.
  // 0: Windows' own.
  int notification_style;
  // The buttons of the PDF viewer. #classic-pdf in chrome://flags wins.
  // 25: a row of blue ones at the bottom right. 47: a dark toolbar and round
  // zoom buttons, and all that goes away when you read. 66: the same with other
  // buttons. 0: today's.
  int pdf_toolbar_style;

  // ---- Small things in the address bar and around the page
  // The magnifying glass on a page that's bigger or smaller than usual.
  // #classic-zoom in chrome://flags wins.
  bool has_zoom_icon;
  // "Pop-up blocked" next to the icon for a moment.
  bool shows_blocked_text;
  // The full screen message. 5: black at the top edge. 25: white below it. 47:
  // the same, larger. 66: dark, with the key in a box.
  int full_screen_message_style;

  // ---- Form controls in pages
  // Colors and sizes are in the era's pages/controls/controls.css.
  // Buttons, checkboxes, scrollbars and so on like Windows draws them.
  bool windows_controls;
  // Or gray ones that Chrome drew itself, like Chrome 66. If neither: today's.
  // #classic-controls in chrome://flags wins.
  bool old_chrome_controls;
  // The width of a text field is so many characters. If yes: of whole pixels.
  bool text_field_whole_pixels;

  // ---- Players in pages, <audio> and <video>
  // Everything else about them is in the era's pages/player/player.css.
  // The height of an <audio>, unless the page says something else.
  int player_audio_height;
  // How the time is written, by the Chrome version that did it so:
  // 5: 00:05.
  // 25: 0:05, or 00:05 and 0:00:05 when the whole length needs that many
  // digits.
  int player_time_format;
  // A smaller player leaves out the time.
  int player_time_min_width;
  // Over a playing video, a mouse that doesn't move for a moment hides the
  // buttons. Or only a mouse that leaves the video does.
  bool player_hides_under_still_mouse;

  // ---- Printing
  // "Print..." shows Chrome's own window with a preview. If not, Windows' print
  // dialog comes right away.
  bool has_print_preview;

  // ---- Menus
  // Menus as Windows draws them, with the old entries. If not: Chromium's own,
  // and the rest here doesn't count. #classic-menus in chrome://flags wins.
  bool has_old_menus;
  // Drawn by us instead: white and flat. What's in the menus isn't a number:
  // see menus.json.
  bool menus_are_flat;
  // In those: the height of a row, small triangles at submenus (and the old
  // full screen picture) or today's arrows, and the row under the mouse.
  int flat_menu_row_height;
  // The same, in menus with icons and in the main menu.
  int flat_menu_icon_row_height;
  bool flat_menu_has_triangles;
  uint32_t flat_menu_selected_color;
  uint32_t flat_menu_selected_text_color;
  // Shortcuts for everything when you right-click a page, not only for text.
  bool context_menu_has_shortcuts;
  // And when you right-click a tab.
  bool tab_menu_has_shortcuts;
  // Items with the names of Chrome 47 and newer: "Copy image address" and not
  // "Copy image URL".
  bool context_menu_is_newer;
  // The main menu is one that Windows draws, like the page menu. If not, it can
  // have rows of buttons: "edit_buttons" and "zoom_buttons" in menus.json.
  bool main_menu_is_native;
  // In menus without icons: the space with a line between two items, ...
  int menu_line_height;
  // ... the least space after a text and before a shortcut, and after those.
  int menu_space_after_text;
  int menu_space_before_shortcut;
  int menu_space_at_end;
  uint32_t menu_shortcut_color;

  // ---- What the toolbar has
  // The go button after the address bar.
  bool has_go_button;
  // The page menu. Without it the wrench menu holds everything.
  bool has_page_menu;
  // The star at the end of the address bar, or a button in front of it.
  bool star_inside_address_bar;
  // The page, lock or warning icon in front of the address, or only a lock or
  // warning behind it.
  bool icon_before_address;
  // "www.google.com" instead of "http://www.google.com/".
  bool hides_http;
  // The gray "(Type to search)".
  bool has_type_to_search_hint;
  // The new tab button's picture is only the edge, and the frame's tab picture
  // goes inside it. Or it's a complete picture.
  bool has_filled_new_tab_button;
  // The light line and round corners in the toolbar's top rows.
  bool has_toolbar_shine;
  // A theme can paint behind the toolbar's buttons: theme_button_background.
  bool theme_paints_behind_buttons;

  // ---- Colors
  // "1 of 5" in the find bar.
  uint32_t find_bar_count_color;
  // The toolbar where its picture (theme_toolbar) isn't drawn. To change the
  // toolbar itself, change the picture.
  uint32_t toolbar_color;
  // The line under the toolbar.
  uint32_t toolbar_line_color;
  // The line at the top of the download shelf.
  uint32_t download_shelf_line_color;
  // Selected text in dialogs.
  uint32_t text_selection_color;
  uint32_t text_selection_text_color;
  // Info bars go from one color at the top to another at the bottom. Most of
  // them are warnings.
  uint32_t info_bar_warning_top_color;
  uint32_t info_bar_warning_bottom_color;
  // Something was done, like "Installed theme".
  uint32_t info_bar_notice_top_color;
  uint32_t info_bar_notice_bottom_color;
  // A page uses something or asks for it.
  uint32_t info_bar_permission_top_color;
  uint32_t info_bar_permission_bottom_color;
  // The window's frame, for the parts its picture doesn't reach.
  uint32_t frame_color;
  uint32_t frame_inactive_color;
  // The same in incognito windows.
  uint32_t incognito_frame_color;
  uint32_t incognito_frame_inactive_color;
  // The toolbar, address bar and tabs are dark in incognito windows without a
  // theme, with light icons.
  bool incognito_is_dark;
  // The text on background tabs.
  uint32_t background_tab_text_color;
  uint32_t bookmark_text_color;
  // The line around the bookmark bar on a new tab. A theme's ntp_header wins.
  uint32_t new_tab_bar_outline_color;
  // There, the bar is a box with round corners. If not: a flat bar with these
  // two colors, and the space around the buttons is empty.
  bool new_tab_bar_is_box;
  uint32_t new_tab_bar_flat_color;
  uint32_t new_tab_bar_flat_line_color;
  // How high it is there, and the space around the box.
  int new_tab_bar_height;
  int new_tab_bar_margin_x;
  int new_tab_bar_margin_y;
  // How much of the toolbar it covers there.
  int new_tab_bar_toolbar_overlap;
  // The address bar on secure pages, and the word "https" there.
  uint32_t secure_background_color;
  uint32_t secure_scheme_color;
  // The "https" of a page with a bad certificate, and the slash through it.
  uint32_t insecure_scheme_color;
  uint32_t insecure_slash_color;

  friend bool operator==(const EraNumbers&, const EraNumbers&) = default;
};

}  // namespace classic

#endif  // UI_CLASSIC_ERA_NUMBERS_H_
