// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_RENDERER_CONTEXT_MENU_CLASSIC_CONTEXT_MENU_H_
#define CHROME_BROWSER_RENDERER_CONTEXT_MENU_CLASSIC_CONTEXT_MENU_H_

#include "chrome/browser/ui/classic_era/menu_commands.h"

namespace content {
struct ContextMenuParams;
}

namespace ui {
class SimpleMenuModel;
}

// Turns 156's menu of a page into the one of old Chromes: their names, no icons,
// and only the items in the era's menus.json, in that order.
// Chrome 5: RenderViewContextMenu::InitMenu()
void MakeClassicContextMenu(ui::SimpleMenuModel& menu,
                            const content::ContextMenuParams& params,
                            const classic::OpenPage& open_page);

// Whether the old menu showed the shortcut of this item. Only those for editing
// text.
bool HasClassicContextMenuShortcut(int command_id);

#endif  // CHROME_BROWSER_RENDERER_CONTEXT_MENU_CLASSIC_CONTEXT_MENU_H_
