// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/classic_era/classic_player.h"

#include <string>
#include <utility>

#include "components/grit/components_resources.h"
#include "content/public/browser/render_process_host.h"
#include "ipc/ipc_channel_proxy.h"
#include "mojo/public/cpp/bindings/associated_remote.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"

namespace classic {

chrome::mojom::ClassicPlayerPtr GetClassicPlayer() {
  auto player = chrome::mojom::ClassicPlayer::New();
  if (const std::string* const file = PlayerFile()) {
    player->css = *file;
  } else {
    // Chrome 5's. Another era's is swapped in like a picture.
    player->css =
        ui::ResourceBundle::GetSharedInstance().LoadDataResourceString(
            PictureForEra(IDR_CLASSIC_PLAYER_CSS));
  }
  const EraNumbers& numbers = Numbers();
  player->audio_height = numbers.player_audio_height;
  player->time_format = numbers.player_time_format;
  player->time_min_width = numbers.player_time_min_width;
  player->hides_under_still_mouse = numbers.player_hides_under_still_mouse;
  return player;
}

void UpdateClassicPlayers() {
  const chrome::mojom::ClassicPlayerPtr player = GetClassicPlayer();
  for (auto it = content::RenderProcessHost::AllHostsIterator(); !it.IsAtEnd();
       it.Advance()) {
    content::RenderProcessHost* const process = it.GetCurrentValue();
    if (!process->IsInitializedAndNotDead() || !process->GetChannel()) {
      continue;
    }
    mojo::AssociatedRemote<chrome::mojom::RendererConfiguration> page;
    process->GetChannel()->GetRemoteAssociatedInterface(&page);
    page->SetClassicPlayer(player.Clone());
    page->SetPrintPreview(Numbers().has_print_preview);
  }
}

}  // namespace classic
