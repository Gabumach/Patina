// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_EXTENSIONS_CLASSIC_INSTALLED_BUBBLE_H_
#define CHROME_BROWSER_UI_EXTENSIONS_CLASSIC_INSTALLED_BUBBLE_H_

#include "base/functional/callback_forward.h"
#include "ui/gfx/native_ui_types.h"

class ExtensionPostInstallDialogModel;

namespace extensions {

// Chrome 5 and 25: extension_installed_bubble.cc, what points at the button of
// an extension you've just installed.
//
// `has_button` is about the toolbar. `show_shortcuts` opens the page where you
// change keyboard shortcuts, `on_closed` runs when the bubble is gone.
// Returns false, without taking `on_closed`, if there's nothing to point at.
bool ShowClassicInstalledBubble(gfx::NativeWindow parent,
                                const ExtensionPostInstallDialogModel& model,
                                bool has_button,
                                base::OnceClosure show_shortcuts,
                                base::OnceClosure& on_closed);

}  // namespace extensions

#endif  // CHROME_BROWSER_UI_EXTENSIONS_CLASSIC_INSTALLED_BUBBLE_H_
