// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_RENDERER_CONTEXT_MENU_CLASSIC_CONTEXT_MENU_H_
#define CHROME_BROWSER_RENDERER_CONTEXT_MENU_CLASSIC_CONTEXT_MENU_H_

namespace content {
struct ContextMenuParams;
}

namespace ui {
class SimpleMenuModel;
}

// Turns 156's menu of a page into the one of old Chromes: only their items, in
// their order and with their names, and no icons. Items of extensions and of
// the page itself stay as they are.
// Chrome 5: RenderViewContextMenu::InitMenu()
void MakeClassicContextMenu(ui::SimpleMenuModel& menu,
                            const content::ContextMenuParams& params);

// Whether the old menu showed the shortcut of this item. Only those for editing
// text.
bool HasClassicContextMenuShortcut(int command_id);

#endif  // CHROME_BROWSER_RENDERER_CONTEXT_MENU_CLASSIC_CONTEXT_MENU_H_
