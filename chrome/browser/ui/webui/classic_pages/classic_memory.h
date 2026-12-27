// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_MEMORY_H_
#define CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_MEMORY_H_

#include <memory>

namespace content {
class WebUIMessageHandler;
}

namespace classic {

// Answers chrome.send('getMemory', [id]) of chrome://memory with
// cr.webUIResponse(id, true, {browsers: [...], processes: [...]}).
// Chrome 5: AboutMemoryHandler, in browser_about_handler.cc
std::unique_ptr<content::WebUIMessageHandler> MakeMemoryHandler();

}  // namespace classic

#endif  // CHROME_BROWSER_UI_WEBUI_CLASSIC_PAGES_CLASSIC_MEMORY_H_
