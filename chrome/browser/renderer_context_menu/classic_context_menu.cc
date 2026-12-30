// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/renderer_context_menu/classic_context_menu.h"

#include <optional>
#include <string>

#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/ui/classic_era/menu_commands.h"
#include "chrome/grit/generated_resources.h"
#include "content/public/browser/context_menu_params.h"
#include "third_party/blink/public/mojom/context_menu/context_menu.mojom.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/models/image_model.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/menus/simple_menu_model.h"

namespace {

// Items of a page's own menu, and of extensions.
bool IsCustomItem(int id) {
  return (id >= IDC_CONTENT_CONTEXT_CUSTOM_FIRST &&
          id < IDC_EXTENSIONS_CONTEXT_CUSTOM_FIRST) ||
         (id >= IDC_EXTENSIONS_CONTEXT_CUSTOM_FIRST &&
          id < IDC_CONTENT_CONTEXT_OPENLINKNEWTAB);
}

void SetLabel(ui::SimpleMenuModel& menu, int id, int string_id) {
  if (const std::optional<size_t> index = menu.GetIndexOfCommandId(id)) {
    menu.SetLabel(*index, l10n_util::GetStringUTF16(string_id));
  }
}

// What the menu of a text field had. 156 leaves out some of it when a word is
// misspelled, and "Delete" always.
void AddEditableItems(ui::SimpleMenuModel& menu) {
  if (!menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_PASTE)) {
    return;
  }
  if (!menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_UNDO)) {
    menu.AddItemWithStringId(IDC_CONTENT_CONTEXT_UNDO,
                             IDS_CONTENT_CONTEXT_UNDO);
    menu.AddItemWithStringId(IDC_CONTENT_CONTEXT_REDO,
                             IDS_CONTENT_CONTEXT_REDO);
  }
  menu.AddItemWithStringId(IDC_CONTENT_CONTEXT_DELETE,
                           IDS_CLASSIC_CONTEXT_DELETE);
  if (!menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_SELECTALL)) {
    menu.AddItemWithStringId(IDC_CONTENT_CONTEXT_SELECTALL,
                             IDS_CONTENT_CONTEXT_SELECTALL);
  }
}

void SetOldNames(ui::SimpleMenuModel& menu,
                 const content::ContextMenuParams& params) {
  SetLabel(menu, IDC_CONTENT_CONTEXT_OPENLINKOFFTHERECORD,
           IDS_CONTENT_CONTEXT_OPENLINKOFFTHERECORD);
  SetLabel(menu, IDC_CONTENT_CONTEXT_COPYIMAGELOCATION,
           IDS_CLASSIC_CONTEXT_COPY_IMAGE_URL);
  SetLabel(menu, IDC_CONTENT_CONTEXT_COPYAVLOCATION,
           params.media_type == blink::mojom::ContextMenuDataMediaType::kVideo
               ? IDS_CLASSIC_CONTEXT_COPY_VIDEO_URL
               : IDS_CLASSIC_CONTEXT_COPY_AUDIO_URL);
  SetLabel(menu, IDC_CONTENT_CONTEXT_CONTROLS,
           IDS_CLASSIC_CONTEXT_SHOW_CONTROLS);
  SetLabel(menu, IDC_SPELLCHECK_MENU, IDS_CLASSIC_CONTEXT_SPELLCHECK_MENU);
  SetLabel(menu, IDC_CONTENT_CONTEXT_INSPECTELEMENT,
           IDS_CLASSIC_CONTEXT_INSPECT_ELEMENT);
  for (const int id :
       {IDC_CONTENT_CONTEXT_SEARCHWEBFOR, IDC_CONTENT_CONTEXT_GOTOURL}) {
    if (const std::optional<size_t> index = menu.GetIndexOfCommandId(id)) {
      // The quotes around the text, not those inside it.
      std::u16string label = menu.GetLabelAt(*index);
      const size_t start = label.find(u'\u201C');
      const size_t end = label.rfind(u'\u201D');
      if (start != std::u16string::npos && end != std::u16string::npos) {
        label[start] = label[end] = u'\'';
        menu.SetLabel(*index, label);
      }
    }
  }
}

}  // namespace

void MakeClassicContextMenu(ui::SimpleMenuModel& menu,
                            const content::ContextMenuParams& params,
                            const classic::OpenPage& open_page) {
  const char* const name =
      params.is_editable ? classic::kTextFieldMenu : classic::kPageMenu;
  if (!classic::GetMenu(name)) {
    return;
  }
  for (size_t i = 0; i < menu.GetItemCount(); ++i) {
    if (!IsCustomItem(menu.GetCommandIdAt(i))) {
      menu.SetIcon(i, ui::ImageModel());
    }
  }
  // Today it's Google Lens, if Google is the search engine.
  if (const std::optional<size_t> index =
          menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_SEARCHLENSFORIMAGE)) {
    menu.SetLabel(*index,
                  l10n_util::GetStringFUTF16(
                      IDS_CONTENT_CONTEXT_SEARCHWEBFORIMAGE, u"Google"));
  }
  // Chrome 47 and 66 left out the same as 156.
  if (!classic::Numbers().context_menu_is_newer) {
    if (params.is_editable) {
      AddEditableItems(menu);
    }
    SetOldNames(menu, params);
  }

  const bool is_whole_page = menu.GetIndexOfCommandId(IDC_SAVE_PAGE).has_value();
  classic::ArrangeMenu(name, menu, open_page,
                       {is_whole_page ? "print_selection" : "print",
                        is_whole_page ? "cast_video" : "cast"});
}

bool HasClassicContextMenuShortcut(int command_id) {
  if (classic::Numbers().context_menu_has_shortcuts) {
    return true;
  }
  switch (command_id) {
    case IDC_CONTENT_CONTEXT_UNDO:
    case IDC_CONTENT_CONTEXT_REDO:
    case IDC_CONTENT_CONTEXT_CUT:
    case IDC_CONTENT_CONTEXT_COPY:
    case IDC_CONTENT_CONTEXT_PASTE:
    case IDC_CONTENT_CONTEXT_PASTE_AND_MATCH_STYLE:
    case IDC_CONTENT_CONTEXT_SELECTALL:
      return true;
    default:
      return false;
  }
}
