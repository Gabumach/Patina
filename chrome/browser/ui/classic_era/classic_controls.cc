// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/classic_era/classic_controls.h"

#include <utility>

#include "base/no_destructor.h"
#include "base/scoped_observation.h"
#include "chrome/browser/ui/classic_era/windows_controls.h"
#include "components/grit/components_resources.h"
#include "content/public/browser/render_process_host.h"
#include "ipc/ipc_channel_proxy.h"
#include "mojo/public/cpp/bindings/associated_remote.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/look.h"
#include "ui/native_theme/native_theme.h"
#include "ui/native_theme/native_theme_observer.h"

namespace classic {

namespace {

chrome::mojom::ClassicControlsPtr MakeControls() {
  auto controls = chrome::mojom::ClassicControls::New();
  const ControlsStyle style = GetControlsStyle();
  if (style == ControlsStyle::kModern) {
    return controls;
  }
  if (style == ControlsStyle::kChrome) {
    controls->old_chrome = true;
    // The era's own file is about the controls that the era has.
    const std::string* const file =
        Numbers().windows_controls ? nullptr : ControlsFile();
    controls->css =
        file ? *file
             : ui::ResourceBundle::GetSharedInstance().LoadDataResourceString(
                   IDR_OLD_CHROME_CONTROLS_CSS);
    return controls;
  }
  controls->text_field_whole_pixels = Numbers().text_field_whole_pixels;
  AddWindowsControls(*controls);
  if (controls->pictures.empty()) {
    return controls;
  }
  if (const std::string* const file =
          Numbers().windows_controls ? ControlsFile() : nullptr) {
    controls->css = *file;
  } else {
    // Chrome 5's. Another era's is swapped in like a picture.
    controls->css =
        ui::ResourceBundle::GetSharedInstance().LoadDataResourceString(
            PictureForEra(IDR_CLASSIC_CONTROLS_CSS));
  }
  return controls;
}

// Keeps them, and notices when Windows gets another theme.
class Controls : public ui::NativeThemeObserver {
 public:
  Controls() : controls_(MakeControls()) {
    observation_.Observe(ui::NativeTheme::GetInstanceForNativeUi());
  }

  const chrome::mojom::ClassicControlsPtr& get() const { return controls_; }

  void Update() {
    chrome::mojom::ClassicControlsPtr controls = MakeControls();
    if (controls == controls_) {
      return;
    }
    controls_ = std::move(controls);
    for (auto it = content::RenderProcessHost::AllHostsIterator();
         !it.IsAtEnd(); it.Advance()) {
      content::RenderProcessHost* const process = it.GetCurrentValue();
      if (!process->IsInitializedAndNotDead() || !process->GetChannel()) {
        continue;
      }
      mojo::AssociatedRemote<chrome::mojom::RendererConfiguration> page;
      process->GetChannel()->GetRemoteAssociatedInterface(&page);
      page->SetClassicControls(controls_.Clone());
    }
  }

 private:
  // ui::NativeThemeObserver:
  void OnNativeThemeUpdated(ui::NativeTheme* observed_theme) override {
    Update();
  }

  chrome::mojom::ClassicControlsPtr controls_;
  base::ScopedObservation<ui::NativeTheme, ui::NativeThemeObserver>
      observation_{this};
};

Controls& GetControls() {
  static base::NoDestructor<Controls> controls;
  return *controls;
}

}  // namespace

chrome::mojom::ClassicControlsPtr GetClassicControls() {
  return GetControls().get().Clone();
}

void UpdateClassicControls() {
  GetControls().Update();
}

}  // namespace classic
