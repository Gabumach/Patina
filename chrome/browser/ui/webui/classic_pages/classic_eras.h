// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_ERAS_H_
#define CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_ERAS_H_

#include <memory>
#include <string>
#include <string_view>

#include "base/files/file_path.h"

namespace content {
class WebUIMessageHandler;
}

namespace classic {

// The browser's half of chrome://eras (classic/eras/5/pages/eras):
//   chrome.send('getEras', [callback id])     -> {eras: [...], looks: {...}}
//   chrome.send('setLook', [flag, choice])    like in chrome://flags
//   chrome.send('importEra', [callback id])   -> {name: ...} or {error: ...}
std::unique_ptr<content::WebUIMessageHandler> MakeErasHandler();

// "preview/47.png" -> classic/eras/47/preview.png. Empty for something else.
base::FilePath EraPreviewFile(std::string_view path);

}  // namespace classic

#endif  // CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_ERAS_H_
