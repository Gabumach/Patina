// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef COMPONENTS_CONSTRAINED_WINDOW_MODAL_DIALOG_HOST_PROPERTY_H_
#define COMPONENTS_CONSTRAINED_WINDOW_MODAL_DIALOG_HOST_PROPERTY_H_

#include "base/functional/callback.h"
#include "ui/base/class_property.h"
#include "ui/gfx/geometry/rect.h"

namespace web_modal {
class ModalDialogHost;
}

namespace constrained_window {
using DialogArea = base::RepeatingCallback<gfx::Rect()>;
}

DECLARE_UI_CLASS_PROPERTY_TYPE(web_modal::ModalDialogHost*)
DECLARE_UI_CLASS_PROPERTY_TYPE(constrained_window::DialogArea*)

namespace constrained_window {

// A property key to store a pointer to the ModalDialogHost associated with a
// window.
extern const ui::ClassProperty<web_modal::ModalDialogHost*>* const
    kModalDialogHostKey;

// The area on the screen that a dialog wants to be in the middle of, if not
// where dialogs are normally.
extern const ui::ClassProperty<DialogArea*>* const kDialogAreaKey;

}  // namespace constrained_window

#endif  // COMPONENTS_CONSTRAINED_WINDOW_MODAL_DIALOG_HOST_PROPERTY_H_
