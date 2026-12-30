# Menus: menus.json

What's in the menus of a look, in which order and under which name, is in
`classic/eras/<look>/menus.json`. No build: save the file, and the next menu you open is
the new one.

The quickest way to start is a copy of what's there:

    python classic/new.py menus --era mine

    {
      "main": [
        "new_tab", "new_window",
        "-",
        {"id": "settings", "name": "Options"},
        {"name": "Tools", "items": ["task_manager", "developer_tools"]},
        {"name": "Weather", "open": "https://example.com/"},
        "-",
        "exit",
      ],
      "tab": ["reload", "close", "-", "..."],
    }

**The menus**: `main` (wrench), `page_button` (Chrome 5's second button, turned on with
`"has_page_menu"` in `era.json`), `tab`, `page`, `text_field` (a page's menu while you're
in a text field), `address_bar`, `bookmark`. A menu that isn't in the file comes from the
look in `based_on`, and an empty one (`"tab": []`) is Chromium's own.

**An item** is a name from the lists below, or `{...}` with:

| | |
|---|---|
| `"id"` | the name from the lists |
| `"name"` | another text. English ones are translated with `translations/<language>.json` of the look. `&` is before the underlined letter. `$brand{long}` is "Google Chrome", "Chromium" or your own name, `$brand{short}` "Chrome". `"IDS_ABOUT"` uses one of Chrome's own texts, in all languages |
| `"items"` | a submenu. Needs a `"name"`, or `"id": "bookmarks_menu"` |
| `"open"` | a page: `https://`, `http://` or `chrome://`. Needs a `"name"` |
| `"shortcut"` | `false` hides "Ctrl+T" and the like. The keys still work |
| `"brand"` | `"chrome"`, `"chromium"` or `"own"`: only there with this name and logo |

- `"-"` is a line. Two in a row, or one with nothing above or below it, don't show.
- `"..."` stands for everything that the list doesn't mention. Only in the right-click
  menus. Without it, those items are left out.
- What makes no sense at a place isn't there: `save_image` only shows on a picture.
- `//` starts a comment, and a comma after the last item is fine.
- **Mistakes** never break the browser: an unknown name is skipped, and if the whole file
  can't be read, the menus of the look in `based_on` stay. `chrome://eras` says what's
  wrong, and which commands your menus don't have.
- A menu can only use the commands below and open pages. It can't run programs.
- `chrome://flags/#classic-menus` on `modern` or `native` turns these files off.

**Sizes, spaces and colors** of the menus are numbers in `era.json`: everything that
starts with `menu_`. So are those of the find bar (`find_bar_`), the download bar
(`download_bar_`), and the box behind the icon in the address bar (`page_info_width`).
`"main_menu_is_native": true` draws the main menu like Windows' own, as in Chrome 5; then
`edit_buttons` and `zoom_buttons` are normal items.

## `main` and `page_button`

| Name | Text | |
|---|---|---|
| `new_tab` | New tab |  |
| `new_window` | New window |  |
| `new_incognito_window` | New Incognito window |  |
| `reopen_closed_tab` | Reopen closed tab |  |
| `edit_buttons` | Edit | The row "Edit" with the buttons Cut, Copy and Paste |
| `zoom_buttons` | Zoom | The row "Zoom" with - 100% + and full screen |
| `cut` | Cut |  |
| `copy` | Copy |  |
| `paste` | Paste |  |
| `find` | Find... |  |
| `save_page` | Save page as... |  |
| `print` | Print... |  |
| `zoom_in` | Larger |  |
| `zoom_normal` | Normal |  |
| `zoom_out` | Smaller |  |
| `full_screen` | Full screen |  |
| `translate` | Translate... |  |
| `cast` | Cast... |  |
| `history` | History |  |
| `history_menu` | History | History as a submenu, with the closed tabs |
| `downloads` | Downloads |  |
| `bookmarks_menu` | Bookmarks | The submenu with the bookmarks. "items" is what comes before them |
| `bookmark_manager` | Open bookmarks manager |  |
| `show_bookmarks_bar` | Show bookmarks bar |  |
| `bookmark_page` | Bookmark this tab... |  |
| `bookmark_all_tabs` | Bookmark all tabs... |  |
| `import_bookmarks` | Import bookmarks and settings... |  |
| `tab_groups_menu` | Tab groups | The submenu with the saved tab groups |
| `extensions` | Extensions |  |
| `passwords` | Password Manager |  |
| `create_shortcut` | Create shortcut... |  |
| `task_manager` | Task manager |  |
| `clear_data` | Delete browsing data... |  |
| `encoding` | Encoding | Always gray: the browser finds it out |
| `view_source` | View source |  |
| `developer_tools` | Developer tools |  |
| `javascript_console` | JavaScript console |  |
| `report_issue` | Report an issue... |  |
| `search_tabs` | Tab search |  |
| `name_window` | Name window... |  |
| `reading_mode` | Reading mode |  |
| `performance` | Performance |  |
| `qr_code` | Create QR code |  |
| `sign_in` | Sign in to Chromium... | Opens the settings for signing in and sync |
| `settings` | Settings |  |
| `about` | About Chromium |  |
| `help` | Help center |  |
| `exit` | Exit |  |

## `tab`: right-click a tab

`new_tab`, `new_tab_to_right`, `reload`, `duplicate`, `pin`, `mute`, `add_to_group`,
`remove_from_group`, `move_to_new_window`, `close`, `close_others`, `close_to_right`,
`reopen_closed_tab`, `bookmark_all_tabs`

## `page` and `text_field`: right-click a page

`spelling_suggestions`, `spelling_suggestion_web`, `no_spelling_suggestions`,
`add_to_dictionary`, `open_link_in_new_tab`, `open_link_in_new_window`,
`open_link_in_incognito`, `open_link_as_user`, `open_link_with`, `save_link`,
`copy_link`, `copy_link_text`, `load_image`, `save_image`, `copy_image_address`,
`copy_image`, `open_image_in_new_tab`, `search_image`, `search_image_google`,
`media_loop`, `media_controls`, `save_media`, `copy_media_address`,
`open_media_in_new_tab`, `picture_in_picture`, `rotate_right`, `rotate_left`,
`save_plugin`, `undo`, `redo`, `cut`, `copy`, `paste`, `paste_plain`, `delete`,
`spelling_menu`, `writing_direction_menu`, `select_all`, `go_to_address`, `search_web`,
`back`, `forward`, `reload`, `exit_full_screen`, `save_page`, `print`,
`print_selection`, `cast`, `cast_video`, `qr_code`, `translate`, `page_items`,
`extension_items`, `view_source`, `page_info`, `reload_frame`, `view_frame_source`,
`reload_app`, `restart_app`, `inspect_background_page`, `inspect`

- `spelling_suggestion_web`: From Google's spelling checker
- `rotate_right`: Of a plugin
- `rotate_left`: Of a plugin
- `go_to_address`: If the selected text is an address
- `search_web`: For the selected text
- `print_selection`: Only the selected text
- `cast_video`: When you click a video
- `page_items`: Items that a page adds
- `extension_items`: Items that extensions add

## `address_bar`: right-click the address bar

`undo`, `cut`, `copy`, `paste`, `paste_and_go`, `delete`, `select_all`,
`search_engines`, `show_full_addresses`

## `bookmark`: right-click a bookmark or the bookmarks bar

`open`, `open_in_new_window`, `open_in_incognito`, `open_in_tab_group`, `edit`,
`rename`, `cut`, `copy`, `paste`, `delete`, `add_page`, `add_folder`,
`bookmark_manager`, `show_apps`, `show_bar`

- `open`: In a new tab. All, for a folder
- `open_in_tab_group`: Only for a folder
- `rename`: Only for a folder
