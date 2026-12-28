// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_SETTINGS_H_
#define CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_SETTINGS_H_

#include <memory>

namespace content {
class WebUIMessageHandler;
}

namespace classic {

// What the old settings pages (classic/eras/25/pages/classic-settings) need and
// today's don't have:
//   chrome.send('getUsers', [callback id])
//     -> {users: [{folder, name, picture, index, isCurrent}...],
//         next: {name, index}, canAdd, canDelete}
//     Fires "users-changed" from then on.
//   chrome.send('createUser', [name, picture index])
//   chrome.send('deleteUser', [folder])
//   chrome.send('clearData', [callback id, [settings of the checkboxes],
//   period])
std::unique_ptr<content::WebUIMessageHandler> MakeSettingsHandler();

}  // namespace classic

#endif  // CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_SETTINGS_H_
