// Copyright 2019 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "third_party/blink/renderer/modules/media_controls/elements/media_control_volume_control_container_element.h"

#include "third_party/blink/renderer/core/dom/dom_token_list.h"
#include "third_party/blink/renderer/core/dom/events/event.h"
#include "third_party/blink/renderer/core/geometry/dom_rect.h"
#include "third_party/blink/renderer/modules/media_controls/elements/media_control_consts.h"
#include "third_party/blink/renderer/modules/media_controls/elements/media_control_elements_helper.h"
#include "third_party/blink/renderer/modules/media_controls/media_controls_impl.h"

namespace blink {

MediaControlVolumeControlContainerElement::
    MediaControlVolumeControlContainerElement(MediaControlsImpl& media_controls)
    : MediaControlDivElement(media_controls) {
  SetShadowPseudoId(
      AtomicString("-webkit-media-controls-volume-control-container"));
  MediaControlElementsHelper::CreateDiv(
      AtomicString("-webkit-media-controls-volume-control-hover-background"),
      this);

  CloseContainer();
}

void MediaControlVolumeControlContainerElement::OpenContainer() {
  classList().Remove(AtomicString(kClosedCSSClass));
}

void MediaControlVolumeControlContainerElement::CloseContainer() {
  classList().Add(AtomicString(kClosedCSSClass));
}

void MediaControlVolumeControlContainerElement::DefaultEventHandler(
    Event& event) {
  if (event.type() == event_type_names::kMouseover) {
    // Chrome 5's volume popup is above the button, or below it if the page has
    // no space there.
    constexpr double kPopupHeight = 100;
    if (GetBoundingClientRect()->top() < kPopupHeight) {
      classList().Add(AtomicString("at-top"));
    } else {
      classList().Remove(AtomicString("at-top"));
    }
    GetMediaControls().OpenVolumeSliderIfNecessary();
  }

  if (event.type() == event_type_names::kMouseout)
    GetMediaControls().CloseVolumeSliderIfNecessary();
}

}  // namespace blink
