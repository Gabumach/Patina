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
