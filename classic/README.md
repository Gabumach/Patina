# The era system

Makes Chromium look like an old Chrome, and moves that look to newer Chromiums.

    chrome.exe --classic-era=25      without it: what chrome://flags says, or Chrome 47

## Where things go

| What | Where |
|---|---|
| Which era is running | `ui/classic/classic_era.cc`, ask with `classic::GetEra()` |
| Numbers, yes/no choices and colors | `ui/classic/era_chrome5.cc`, `era_chrome25.cc`, `era_chrome47.cc`, `era_chrome66.cc` (Material Design 1), use with `classic::Numbers().name` |
| Pictures | `chrome/app/theme/default_100_percent/classic/<era>/` + a line in `chrome/app/theme/theme_resources.grd` |
| Which picture replaces which | `chrome/browser/ui/classic_era/era_pictures.cc` |
| Texts in other languages | `classic/translations`, code in `ui/classic/translations.cc` |
| Parts that aren't ours | `classic/origins.json` |

## Your own era or page: just files, no build

    python classic/new.py era 39 --from 25        starts as a copy of Chrome 25
    python classic/new.py page history --era 39   replaces chrome://history there

    classic/eras/39/era.json          numbers, yes/no choices, colors
    classic/eras/39/pictures/*.png    tab_close.png replaces IDR_TAB_CLOSE
    classic/eras/39/pages/history/    index.html and whatever it uses
    classic/eras/39/menus.json        what's in the menus, see MENUS.md

- **Just save the file.** Chrome sees changes in `classic/eras` by itself and shows
  them in all windows: numbers, colors, pictures, new and deleted files, even another
  `based_on`. Tabs that show a changed page reload themselves.
- **An era**: what's missing comes from the era in `based_on`. `eras/5`, `25`, `47`
  and `66` can have an `era.json` too, and then change the built-in ones.
- **Chrome 47** was still mostly Chrome 25: what `eras/47` doesn't have comes from
  `eras/25`. That goes for single files of a page too.
- **A page** in `eras/5/pages` counts for every era that doesn't have its own. A page
  folder without `index.html` means: use Chromium's.
- **Error pages** have three names of their own: `ssl-error` (certificates and all other
  warnings), `malware` (and phishing), `net-error` ("This webpage is not available").
  `new.py page net-error --era 47` starts with a copy of the built-in one. Look at them in
  `chrome://interstitials` (turn it on once in `chrome://chrome-urls`) and
  `chrome://network-error`. They have no address, so Chrome
  puts all files of the folder into the page itself: use plain names, `src="icon.png"`.
  What `classic.data`, `data-text` and `data-do` do: `components/resources/classic/error_page.js`.
- **The player** for `<audio controls>` and `<video controls>` is just CSS and pictures:
  `new.py page player --era 47` copies the built-in one into `pages/player`. What its
  parts are called is at the top of Chrome 5's `player.css`
  (`components/resources/classic/5/player`). Open pages change right away. A folder
  without `player.css`: Chromium's own player, after a reload. How the time is written
  is in `era.json`, `player_...`.
- **Form controls** (buttons, text fields, lists...) are drawn by Windows itself, in the
  look that Windows has. Sizes, colors and everything around that are CSS:
  `new.py page controls --era 47` copies the built-in one into `pages/controls`. Pages see
  it as the browser's own style, so whatever they say themselves wins.
  `"windows_controls": false` in `era.json`: Chromium's own controls. With
  `"old_chrome_controls": true` too: the gray ones that Chrome drew itself until 2020,
  like Chrome 66 (`third_party/blink/renderer/platform/theme/old_chrome_controls.cc`).
  `#classic-controls` in chrome://flags wins.
- Any other name works. One that Chromium doesn't have makes a new `chrome://` page.
- Pages can use `chrome.history`, `downloads`, `bookmarks`, `tabs`, `windows`,
  `sessions`, `topSites` and `management` like an extension, plus `chrome.send()`
  for what Chromium's own version of that page answers. Site icons are at
  `chrome://favicon/<address>`. `fetch()` doesn't work on `chrome://`, use XMLHttpRequest.
  The page's own icon: `<link rel="icon" href="icon.png">`.
- `classic/eras/5` and `25` hold the finished pages of these two looks: new tab, history,
  downloads, extensions, bookmarks and help, in 25 the settings too, and in 5 `about:memory`
  for both. What several pages use is in `shared/`, and every page can load it as
  `shared/js/nav.js`.
- **Settings** are `pages/classic-settings`, although the address says `chrome://settings`.
  Pages below it, like `chrome://settings/content`, stay Chromium's. An `input` or `select`
  with `pref="name"` is all a setting needs, see `settings.js`. `$era{all}` and
  `$era{name}` in the files become the list of eras and the current one.
- Replacing `classic-ntp` (our new tab page) replaces its texts (`strings.js`) too.
- Mistakes in an era show up in a message. Until they're fixed, Chrome keeps looking
  like before.
- This is for our own builds: the files are read from this source folder and aren't
  part of a build you give away. (`--classic-files=<folder>` is for tests.)
- In an installed browser `new.py` works too: `classic/new_data` has the built-in
  numbers, pictures and page templates. After changing `era_chrome*.cc`,
  `era_numbers.h`, a built-in picture or a page in `components/resources/classic`,
  run `python classic/update.py newdata` and commit `classic/new_data`.

The code: `ui/classic/era_files.h`, `chrome/browser/ui/views/classic_era_reloader.cc`
(hot reload), `chrome/browser/ui/webui/classic_pages/`. Which
pages can use which API: `chrome://*/*` in the two `_api_features.json`.

When an era needs something no number or picture can do: add a yes/no to
`era_numbers.h`, give it a value in every `era_chrome*.cc`, and use
it in the drawing code. Every `era.json` can set it right away.

## Choosing and sharing eras: chrome://eras

All looks with a picture: a click changes the whole browser. Below them the name and logo,
window frame, menus and so on, the same settings as in `chrome://flags`. It's a page like any
other, `classic/eras/5/pages/eras`; the browser's half is `classic_pages/classic_eras.cc`.

- **Pages from another look**: every page can come from another era, so Chrome 5 can have
  Chrome 47's new tab page. The same as `#classic-pages` in the flags:
  `--classic-pages=new-tab=47,history=5,print=modern`. Any folder name in `pages/` works too.
  Such a page brings its own files and texts, but the browser's name and logo. Settings, help and
  print also decide whether it's a page or a window (`options_is_window` and so on).
- **In `era.json`**: `"title"` and `"about"` are the texts of the card. `preview.png` next to it is
  the picture, 480x320.
- **A name and logo of its own**: `"brand": {"name": "Mine", "long_name": "My Browser"}`.
  Pictures in the era's `brand` folder replace those with the same name in every page.
  `product_logo_16.png`, `32`, `48`, `256`, `product_logo.png` and `product_logo_name_22.png` are
  also the window's icon and the logos in the browser. `#classic-brand` in the flags wins.
- **Import...** takes a `.zip` with an era's folder and puts it in `classic/eras`, never over one
  that's there. An era's pages can do what the browser's own pages can, so it asks first.
- **An example that's only files**: `classic/eras/14`, Chrome 14. Numbers, pictures, pages and
  `preview.png`, on top of Chrome 25.

## Translations

    classic/translations/de.json              for all eras
    classic/eras/47/translations/de.json      only for this one, on top of that

    {
      "IDS_CLASSIC_CREATE_SHORTCUTS": "&Verknüpfungen erstellen...",
      "Search history": "Verlauf durchsuchen"
    }

- **Just save the file**, like everything else here. The name is the browser's language
  (`--lang=de`); English is `en-US.json`.
- **The real old words**: `eras/5`, `eras/25` and `eras/66` have what Chrome 5, 25 and 66 called
  things that Chromium still has ("Close tab", not "Close"), in English and about 50 other
  languages. Only what's different from today is in there; take a line out and today's text is back.
- **`IDS_...`** is any text of the browser itself, also Chromium's own: search the English
  text in `chrome/app/generated_resources.grd` or `components/*_strings.grdp` to find its
  name. `&` is in front of the letter to press, `$1` is what gets filled in. What a grd
  calls `<ph name="X">$1</ph>` is just `$1` here.
- **Everything else** is the English text of an old page, exactly as it is in the page's
  files, with `$brand{short}` and all.
- What isn't in the file stays English on the old pages, and Chromium's own elsewhere.
  A name that Chromium doesn't have is only a line in the log.
- `"ltr": "rtl"` makes the pages go from right to left.
- **Your own page**: `<script src="shared/translations.js"></script>` first. Then
  `T('Search history')` for one text, `T.all({...})` for a list and
  `T.page(document.body)` for what's in the HTML already. Never put names of bookmarks
  or websites through it.
- Most of it is Google's own, from Chrome 5, 25, 66 and 156. What we wrote ourselves, like
  the newer settings in Chrome 5's window, is still English everywhere.

## Name and logo

    chrome.exe --classic-brand=chrome      or chromium, which is also the default

Works with every era and changes everything at once: texts, logos, pages and the icon of
the window. An era can have its own default, `"brand": "chrome"` in `era.json`; the switch
wins. `chrome.exe` itself keeps the icon and name it was built with.

- **Texts** say Chromium, and become Chrome where they're read (`ui/classic/brand.cc`).
  In a text of ours, "Google Chromium" is the long name: "Google Chrome" or "Chromium".
  "The Chromium Authors" and "Chromium open source project" never change.
- **Pages**: `$brand{long}` and `$brand{short}` in .html, .js and .css files.
- **Pictures** in `pictures/` and `pages/`: `logo.chrome.png` next to `logo.png` is used
  with that brand. `.chromium.png` works too.
- **Error pages**: `<img data-logo="chrome">` is only there with that brand.
- **Built-in logos**: `default_100_percent/classic/<era>/<brand>/`, see `AddLogos()` in
  `era_pictures.cc`.

Chrome's name and logos belong to Google. Use Chromium or your own for builds you give away.

## User picture

The figure left of the tabs, and its menu to switch users
(`chrome/browser/ui/views/frame/classic_avatar.cc`).

- `"has_user_picture": true` in `era.json` shows it as soon as there are two users, like
  Chrome 25. Chrome 5 had no users. `#classic-avatar` in chrome://flags wins.
- `"has_user_button": true` is what Chrome 45 to 68 had instead: a button next to the
  minimize button. Who has no other users and isn't signed in only sees a small figure on
  it. A click opens the menu, a right click lists the other users too:
  `chrome/browser/ui/views/frame/classic_user_button.cc`.
- The 26 old pictures can be chosen in `chrome://settings/manageProfile`. Chromium still
  has them, but turned 24 of them around later. `common/profile_avatar_*.png` are Chrome
  25's again; if an update brings the turned ones back, take ours.
- An era that has `pages/classic-settings` gets that address there, and
  `chrome://settings/clearBrowserData` too: the page opens the box that `location.hash`
  names. What it can ask for is in `chrome/browser/ui/webui/classic_pages/classic_settings.cc`
  (`getUsers`, `createUser`, `deleteUser`, `clearData`). Chrome 5 has a window for that:
  `chrome/browser/ui/views/classic_options/clear_data_window.cc`.
- The + behind the old pictures takes one of your own. It's kept in the profile
  (`ProfileAttributesEntry::SetClassicPicture()`), up to 256 px wide, and goes away when
  you choose another one. The pages use `shared/js/picture.js` (25) and `shared/picture.js`
  (66) for it.

## Apps

`"has_apps_button": true` puts "Apps" in front of the bookmarks, like Chrome 47. Right-click
the bar to hide it. It opens `chrome://apps`, which is `pages/classic-ntp/apps.html` of the
era: Chrome 25's new tab page with only the apps.

Right-click an empty place on the Apps page to add a site with a name, an address and a
picture of your own (`site_box.js`). They're in the user's settings: `classic_ntp.app_sites`.

## Side tabs

156's side tabs ("Show tabs vertically" when you right-click a tab), with the numbers that
start with `side_tab`. Chrome 5 and 14 had side tabs, and `eras/5` and `eras/25` look like
those two. Chrome 47 and 66 had none: theirs are made up. New tabs open at the bottom; in
Chrome 14 it was the top.

## Dark incognito windows

`"incognito_is_dark": true` is Chrome 66's: dark toolbar, tabs and address bar, light icons.
Only without a theme, and menus and dialogs stay light. Icons get their light color from
`classic::GetWindowIcon()`, so a new era needs no second set of pictures.

## Bookmark bar on the new tab page

If it isn't pinned: `"new_tab_bar_is_box": true` is the box with round corners of Chrome 5 to
25; without it, it's the flat, lower bar of 47 and 66. More numbers start with `new_tab_bar`.

## Crashed pages and full screen

`"sad_tab_style"`: 5, 25 (with a button), 47 or 66 (gray). `"full_screen_message_style"`: 5, 25
or 66 ("Press F11 to exit full screen" on a dark box).

## Windows for a page that hangs, and for its cookies

`"page_info_is_list": true`: page info without tabs, like Chrome 14. `"bubble_style"`: whose bubbles
about a page, 25, 47 or 66. `"find_bar_is_box": true`: the find bar of 66.
`"hung_window_has_picture": true`: the frozen tab. `"cookie_window_style"`: 25 or 47, or 0 for
156's own (`site_data/classic_cookie_window.cc`).

`"focus_is_dotted": true`: dots around the button that has the keyboard focus, as before
Material Design. `toolbar_focus_inset` and `menu_button_focus_inset` are how far inside.

`"has_ripples": true`: the ripple of 66 when a button is clicked. Such an era has no gray in its
pictures for pressed buttons, the ripple does that.

## "Google" in the title bar

Chrome 1 to 4 had it next to the window's buttons. An era gets it with two pictures in its
`pictures` folder: `classic_titlebar_logo.png` and `classic_titlebar_logo_light.png`
(for dark frames). Only with the brand "Google Chrome", and not in maximized windows.

## Browser themes

Themes from the Chrome Web Store look like they did in Chrome 5 and 25, incognito windows
included.

- **Icons** of the toolbar get the theme's tint (`"buttons"`), and in Chrome 5 the theme's
  picture behind them: `chrome/browser/ui/classic_era/theme_pictures.cc`,
  `"theme_paints_behind_buttons"` in `era.json`. With some themes that hides
  the icons, as it did in Chrome 5. Set it to `false` in your era if you don't want that.
- **New tab pages** get the theme as CSS variables. Load the file and give every value a
  default for when there's no theme:

      <link id="themevars" rel="stylesheet" href="chrome://theme/css/classic_theme.css">
      color: var(--theme-ntp-text, black);

  The names are in `chrome/browser/ui/webui/classic_theme/classic_theme_css.h`. If the page
  has a function `themeChanged()`, it's called when the theme changes, see `new_tab.js` in
  `eras/25`.
- **Themes without a frame picture** get Windows' frame if that's chosen for the window, so
  Aero Glass works with them: `chrome/browser/win/titlebar_config.cc`.
- **Default tints** are the old ones, in `GetTintInternal()` of `browser_theme_pack.cc`. If
  you change how a theme's pictures are made there, raise `kThemePackVersion`: Chrome keeps
  finished ones in the profile.

**Old theme files (`.crx`) just install.** Drop one on a page or on the tabs, type its path
in the address bar, or click it on the download shelf. Chrome shows `Installed theme "…"`
with Undo and doesn't ask first, like it did then. Themes that a site serves as extensions
install after the download. This is only for themes, they have no code:

- `ThemeFileNavigationThrottle` (`chrome/browser/ui/extensions/`) catches the file.
- `SandboxedUnpacker::ValidateSignature()` accepts the old file format (CRX2), themes that
  the Web Store didn't sign, and themes that somebody packed again (those get an ID made from
  the file). Extensions can't use these.

**Extensions (`.crx`) from any site** install too, for example uBlock Origin from GitHub. The
download shelf asks first, then the install window with the permissions. They have to be
signed in the current format (CRX3), and be Manifest V2 or V3.

**Extensions on the Web Store**, for example to give it an old style: turn on the flag
"Extensions on chrome:// URLs" (`IsScriptableURL()` in `chrome_extensions_client.cc`). Without
it they're blocked there, like in Chrome.

## Old developer tools

Every era opens its own: `"devtools_version"` in `era.json` is 5, 25, 66 (also what's used
if there's no such folder) or 0 for today's. `#classic-devtools` in chrome://flags or
`--classic-devtools=modern` brings back today's everywhere. They're in
`classic/devtools/<version>`, just files: a change shows up the next time they're opened.

The old ones expect an old browser. `bridge.js` in each folder sits in between and
translates what they say into what 156 understands, and back. What 156 can't do anymore
stays empty.

Any other old one: `chrome.exe --custom-devtools-frontend=file:///D:/old-devtools/front_end`.
The folder has to have a `devtools_app.html`. The switch is Chromium's own. Developer tools
can see and do everything on a page, so only use a folder you trust.

## Preferences

Both looks have all of 156's settings. The big ones open today's page.

- **Chrome 5**: a window, `"options_is_window": true` in `era.json`. The code is in
  `chrome/browser/ui/views/classic_options/`, one file per tab. A new checkbox is one line,
  `AddCheck({"name.of.setting", IDS_TEXT})`. Settings that are a number need their `on` and
  `off` too: 1 doesn't always mean on.
- **Chrome 25**: the page above.
- After an update, compare with Chromium's own settings page: it may have new ones.

## Tooltips, tab preview, the mouse over a tab

- **Tooltips** are Windows' own again, `ui/views/corewm/classic_tooltip_win.cc`. `#classic-tooltips`
  in chrome://flags or `--classic-tooltips=modern`: Chromium's. In an era: `has_native_tooltips`.
- **The card with a picture of the page** under a tab is gone, there's a tooltip with the title
  instead. `#classic-tab-preview` or `--classic-tab-preview=always` brings it back
  (`has_tab_preview`). Chrome 5 and 25 only show the title if it's cut off (`tab_tooltip_only_if_cut`).
- **The mouse over a background tab** makes it a third of the selected tab, `tab_hover_opacity`, and
  from Chrome 25 on there's a light under the mouse, `tab_hover_light_opacity`. All `tab_hover_...`
  values are from the old versions' code.
- **What turns while a page loads**: `tab_loading_icon`. The pictures are `classic_throbber.png` and
  `classic_throbber_waiting.png`, square ones next to each other. How it moves is in
  `chrome/browser/ui/views/tabs/tab/classic_loading_icon.cc`.

## Notifications and PDF

- **Notifications** are popups like then, `ui/message_center/views/classic_notification_view.cc`.
  `notification_style` in an era: 5 (blue bar), 25 (gray bar), 47 (white card), 66 (the same with a
  big icon) or 0, Windows' own. The ones of 5 and 25 stay until you close them. Since they don't go
  through Windows, they aren't in its notification center. `#classic-notifications` or
  `--classic-notifications=windows` turns them off.
- 5 and 25 had web pages in their popups. Ours are drawn, with the measures of
  `notification_2line.html`. Buttons of a site are newer; there they look like 47's. 25's menu
  could also move the popups to another corner, ours can't.
- **PDF toolbar**: `pdf_toolbar_style` is 25, 47, 66 or 0 for today's.
  `chrome/browser/resources/pdf/elements/classic_pdf_toolbar.ts`, over the document, and it goes
  away while you read. The engine is today's; it only got room over the first page
  (`setClassicToolbar`). `#classic-pdf` or `--classic-pdf=modern` brings back today's, which has
  page previews and drawing. A new choice counts for PDFs that are opened after it.
- The PDF viewer of 25 was only in Google Chrome. Its buttons are the real pictures; where they
  are and when they go away is from the old toolbar that 47 still had. Chrome 5.0 had no
  viewer, so 5 gets 25's.

## Flags

`chrome://flags` has the look, the name, the window frame, the menus and the zoom at the top. They change all open
windows right away and stay after a restart. All other flags count from the next start.

| Flag | Without the page |
|---|---|
| `#classic-era` | `--classic-era=25` |
| `#classic-brand` | `--classic-brand=chrome` |
| `#window-frame`, Windows' own (the default) | `--disable-windows10-custom-titlebar` |
| `#window-frame`, Classic blue | `--enable-features=ForceXpTheme` |
| `#window-frame`, Flat | `--classic-frame-flag=flat` |
| `#classic-avatar` (User picture) | `--classic-avatar=always` or `never` |
| `#classic-menus` (Menus) | `--classic-menus=old`, `native` or `modern` |
| `#classic-zoom` (Zoom) | `--classic-zoom=icon`, `bubble` or `none` |
| `#classic-controls` (Controls in pages) | `--classic-controls=windows`, `chrome` or `modern` |
| `#classic-notifications` (Notifications) | `--classic-notifications=windows` |
| `#classic-pdf` (PDF toolbar) | `--classic-pdf=modern` |
| `#classic-flash` (Flash) | `--classic-flash=ask`, `always` or `off` |
| `#classic-drm` (Widevine) | `--classic-drm` |
| `#classic-user-scripts` (Always allow user scripts) | `--allow-user-scripts` |

- The switches win from the flags, until you choose something else on the page.
- What's chosen is in `ui/classic/look.h`. `look_flags.cc` (next to `flags_ui_handler.cc`)
  passes the flags to it, and `classic_era_reloader.cc` shows it.
- The page is `pages/flags/`. Chrome 25's is its own. Chrome 5 had none and gets Chrome 11's.
- A page of yours can set them too, if it's a file in `pages/flags/`: `mine.html` there is
  `chrome://flags/mine.html`. See `changeText()` and `change()` in `flags.js`.

## Menus

Old menus are square and grey, drawn by Windows, and only have the old items.
`#classic-menus` in chrome://flags can change that to today's items with the old look
(`native`; flat in Chrome 47 and 66), or to 156's own menus (`modern`, also `"has_old_menus": false` in `era.json`).
The wrench then opens 156's menu too. In the code: `HasOldMenus()` is the look,
`GetMenu()` what's in them, null for 156's own.

- **What's in them** is a file of the era, `menus.json`: order, names, lines, submenus and
  pages of your own. `python classic/new.py menus --era 39` starts one. Everything it can
  do and all names are in [MENUS.md](MENUS.md).
- In the code: `ui/classic/menus.h` reads the file, and `menu_commands.cc`
  (`chrome/browser/ui/classic_era`) has the names. A new one is one line there, then
  `python classic/update.py menus`. Right-click menus are made by 156 and then arranged
  (`ArrangeMenu()`), so new items of a newer Chromium don't show up by themselves. The
  main menu is made from the list (`MenuBuilder`): `classic_app_menu.cc`, and
  `classic_toolbar_menus.cc` if Windows draws it.
- Spaces and the color of shortcuts are the `menu_...` numbers of the era. Drawing:
  `ui/views/controls/menu/`, wherever it asks `HasOldMenus()`.

## Questions, blocked things, zoom and full screen

- What a page wants to use, and "save your password?", is asked in a bar above the page:
  `ClassicQuestionBar` (`chrome/browser/infobars/`). `ClassicPermissionBar`
  (`ui/views/permissions/`) and `ShowClassicBar()` in `manage_passwords_ui_controller.cc`
  fill it. `"asks_in_info_bars": false` gives 156's bubbles back. Clicks in the first half
  second don't count, so that a page can't trick you into "Allow". Questions about two
  sites at once, and the key icon in the address bar, still open 156's bubble.
- Nothing appears in front of the address, neither questions nor signs for microphone and
  camera. `"tab_recording_sign"` says where the signs are: 25 is a red dot that comes and
  goes on the tab's icon (`ClassicRecordingSign` in `ui/views/tabs/tab/`) and a sign next to
  Windows' clock, 32 is a dot at the tab's end and a camera at the end of the address bar.
  `#left-hand-side-activity-indicators` brings 156's way back.
- `#classic-zoom`: icon and bubble, only the bubble (Chrome 5) or nothing.
- Bubbles point at their icon in the address bar, or at its right end if there is none:
  `PointAtIcon()` in `bubble_dialog_delegate_view.cc`.
- Icons for blocked things: `GetClassicBlockedIcon()` in `content_setting_image_model.cc`.
- The full screen message is `ClassicFullscreenMessage` (`ui/views/exclusive_access/`). It
  comes back when the mouse is at the top edge. If a page did it, it always names the site.

## Flash

- Chromium 156 has no plugins any more, so PPAPI (Pepper) is back, from a port of it to new
  versions. It's in `ppapi/`, `content/renderer/pepper/`, `content/ppapi_plugin/` and
  `content/browser/renderer_host/pepper/`. `enable_ppapi` in GN leaves it out.
- The player isn't part of the browser. `chrome/common/classic_flash.cc` finds the one for
  Chrome that's installed in Windows, like Clean Flash. `--ppapi-flash-path=` and
  `--ppapi-flash-version=` use another one.
- `chrome/browser/plugins/flash_sites.h` decides where it may run: `#classic-flash` and
  "Always run on" in the menu of the puzzle piece. Off by default.
- It runs in a sandbox. Its menus wait in `ppb_flash_message_loop_impl.cc`, and
  `SyncMessage::EnableMessagePumping()` keeps Flash awake meanwhile.
- Not there: printing, and Adobe's page for Global Settings.

## DRM (Widevine)

- `chrome://flags/#classic-drm`, off by default, needs a restart. Some paid video sites want it.
- Nothing of it is in a build. With the flag on, the browser gets Widevine from Google, like
  Chrome does. With it off it isn't downloaded, and one from before isn't used.
- Sites that only accept browsers Google approved still refuse, or show low quality.
- On Windows 7, `media/cdm/cdm_module.cc` stands in for two Windows functions that Widevine
  looks for and 7 doesn't have.

## Windows 7, 8 and 8.1

- 64-bit only, Windows 7 with Service Pack 1. XP and Vista: no.
- Chromium needs Windows 10 since 110. What makes it run is by e3kskoy7wqk and others (see
  `origins.json`), 160 of their 345 patches. Left out: 32-bit, their own looks, and what turned
  protection off for everybody.
- Rule: Windows 10 and 11 do what Chromium does. The other way is only taken when the version is
  older or the function is missing (`base::win::GetVersion()`, `GetProcAddress()`).
- Weaker on old Windows, because Windows itself lacks it: parts of the sandbox (blocking
  `win32k`, app containers).
- Not there on 7: Windows Hello, Bluetooth LE,
  notifications of Windows itself.
- Emoji need a font that has them; Windows 7 comes without one unless it's updated.
- To see what a new version needs that Windows 7 hasn't got, compare the imports of the built
  files with the DLLs of a real Windows 7. One missing name there and nothing starts.

## 360EE optimizations

`chrome://flags/#360ee-optimizations`, off by default, needs a restart. What 360 does to look
small, with Chromium's own parts (`chrome/browser/classic_save_memory.cc`):

- Background tabs stop, except the last 5 and those that play, call or may notify. Once a
  minute they run for a few seconds. (Chromium's "infinite tabs freezing".)
- A stopped tab cleans up and gives its memory back to Windows. That's what 360's "clean
  memory" button does; the change is in Blink's `memory_purge_manager.cc`.
- Memory Saver is on unless the settings say otherwise: unloads tabs after hours.
- No empty process waits for the next tab.

Ten busy tabs, right after loading: 4.2 GB to 2.9 GB in RAM, 1.65 to 1.44 GB private (test build).

## GDI text

- "Force GDI font rendering" in chrome://flags, `--disable-direct-write` as a switch, off by
  default. Like in 360Chrome, pages then draw text with Windows' GDI themselves
  (`SkFontHost_win.cpp`). Letters and line heights are those of Chrome 25.
- For that, pages get access to `win32k` and may load fonts from anywhere, so their sandbox is
  weaker (`IsGdiFontRenderer()` in `sandbox_win.cc`).
- Skia is a repository of its own: its part is in `classic/skia`. `update.py deps` puts it back.

## Printing

- `"has_print_preview": false` in `era.json`, like in Chrome 5: Print opens Windows' own
  dialog. `true`, like in Chrome 25: a window with a preview inside the tab.
- That window is `pages/print/`. Without one in the era it's 156's. Chrome 25's is made
  from its own source: `print_window.js` is all of its scripts in one file, and
  `bridge.js` translates between them and the printing code of today. When an update
  breaks printing, look there first.
- Don't name a file there like one of Chromium's (`print_preview.js`): it would get
  Chromium's.
- The frame is `ClassicConstrainedFrame` (`chrome/browser/ui/views/`).
- The preview itself is today's PDF viewer. `window.classicViewerBackground` is its gray.

## Google keys: bring your own

Translate is gray and there's no sync until the browser has Google keys. None come with it.

1. Copy `google_keys.example.gni` to `google_keys.gni` and put your keys between the quotes.
2. `out\Default\args.gn` needs this line once: `import("//classic/google_keys.gni")`
3. Build.

git ignores `google_keys.gni`. Whoever gets a browser you built can read the keys in it.
To try keys without a build, set them as environment variables before starting:
`GOOGLE_API_KEY`, `GOOGLE_DEFAULT_CLIENT_ID`, `GOOGLE_DEFAULT_CLIENT_SECRET`.

## Left out of 156

Old Chromes had none of these, so they're off in every look: the blue bubbles that explain
new things (`kShowPromos` in `feature_promo_controller_impl.cc`), "Install" in the address
bar (`kShowInstallButton` in `pwa_install_page_action.cc`; "Install page as app" is still in
156's menu) and the toolbar's media button (`toolbar_view.cc`).

## Dark mode

Off in both built-in eras: old Chromes had no dark pictures, and 156's dark colors behind
light pictures look broken. The browser stays light, and pages are told that light is
wanted. `"dark_mode": true` in `era.json` lets Windows' dark mode and Chrome's own setting
count again.

Draft for dark assets, **not built yet**:

    classic/eras/47/dark/era.json          only the colors that are different
    classic/eras/47/dark/pictures/*.png    same names as in pictures/

- What isn't in `dark/` comes from the era itself, so one picture is enough to start.
- Only used with `"dark_mode": true` and while dark mode is on. It changes like a saved
  file does: `UseEra()` with the dark files on top.
- Style sheets need no second file: `light-dark(light, dark)`, as in `controls.css`.
- Form controls: Windows only draws light ones. Dark pages keep Chromium's own until
  `dark/pictures` can have them too, with the names from `windows_controls.cc`.

## Adding a built-in era

Only needed if it should work without the `classic` folder.

1. `classic_era.h`: add it to `Era`, and add its `extern const EraNumbers`.
2. `classic_era.cc`: the compiler complains at every `switch` that needs a line.
3. Copy `era_chrome5.cc`, change the numbers, add the file to `ui/classic/BUILD.gn`.
4. Pictures: only the ones that differ. The rest stays Chrome 5's.

## Installer

    autoninja -C out/Win7 mini_installer     # writes out/Win7/mini_installer.exe

- It's Chromium's own, for one user and without admin rights. It installs as
  "Patina": the name, folder and IDs are in `chromium_install_modes.h`, the texts are
  renamed by `create_installer_string_rc.py`. Never change them once people have it: an
  update wouldn't find the old one.
- Unlike Chromium's it shows windows (`classic_setup_window.cc`): the one that Chrome's
  installer had from 2009 to 2013, and before it the question which look to use. It
  leaves Windows' entries for `chrome.exe` and `.crx` alone; they're a normal Chrome's.
- This folder goes to `%LOCALAPPDATA%\Patina\classic` (`classic_files.cc`). An
  update replaces our looks and keeps all others. Only files that git knows get in.
- It asks for the look, for the name and logo, and where to put shortcuts. `classic_shortcuts.cc` in the browser gives
  our shortcuts that name and the look's logo, also when it's changed later. Names and icons
  that somebody chose themselves stay.
- `--do-not-launch-chrome` installs without windows. `setup.exe --uninstall
  --force-uninstall` removes it without asking; `--delete-profile` deletes the data too.

## Rules that keep updates easy

An update only hurts in files that are Chromium's *and* changed by us. So:

- Put code in a file of our own (`classic_*.cc`), and only call it from theirs.
- In their files, change as few lines as possible, and don't reformat the rest.
- To switch something of theirs off, return early instead of deleting their code.

## Moving to a newer Chromium

    git fetch origin tag 162.0.8233.1
    python classic/update.py check 162.0.8233.1     # changes nothing
    python classic/update.py export                 # writes C:\src\classic-patches
    git switch -c classic-162 162.0.8233.1
    gclient sync -D
    python C:/src/classic-patches/update.py apply

`apply` lists the files to fix by hand. Then build, fix what the compiler finds,
and look at everything once: code that merges and builds can still look wrong.
The `classic` branch stays as it was, so there's always a way back.

Skia (draws), V8 (JavaScript), Rust and five others are repositories or downloads of their
own, and `gclient sync` can undo changes there. Ours are kept in `classic/skia/` and
`classic/deps/`. If the build says `SkCreateGdiTypefaceFromData` doesn't exist, or it no longer
starts on Windows 7, this puts them back:

    python classic/update.py deps
