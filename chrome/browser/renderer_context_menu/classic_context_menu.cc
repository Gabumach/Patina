// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/renderer_context_menu/classic_context_menu.h"

#include <algorithm>
#include <optional>
#include <string>

#include "base/containers/fixed_flat_set.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/grit/generated_resources.h"
#include "content/public/browser/context_menu_params.h"
#include "third_party/blink/public/mojom/context_menu/context_menu.mojom.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/models/image_model.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/menus/simple_menu_model.h"

namespace {

// The items that old Chromes had too. Whatever a newer Chromium adds isn't here
// and doesn't show up.
bool IsOldItem(int id) {
  static constexpr auto kOldItems = base::MakeFixedFlatSet<int>({
      // Page
      IDC_BACK,
      IDC_FORWARD,
      IDC_RELOAD,
      IDC_SAVE_PAGE,
      IDC_PRINT,
      IDC_CONTENT_CONTEXT_TRANSLATE,
      IDC_VIEW_SOURCE,
      IDC_CLASSIC_VIEW_PAGE_INFO,
      IDC_CONTENT_CONTEXT_RELOADFRAME,
      IDC_CONTENT_CONTEXT_VIEWFRAMESOURCE,
      IDC_CONTENT_CONTEXT_INSPECTELEMENT,
      IDC_CONTENT_CONTEXT_EXIT_FULLSCREEN,
      // Link
      IDC_CONTENT_CONTEXT_OPENLINKNEWTAB,
      IDC_CONTENT_CONTEXT_OPENLINKNEWWINDOW,
      IDC_CONTENT_CONTEXT_OPENLINKOFFTHERECORD,
      IDC_CONTENT_CONTEXT_OPENLINKWITH,
      IDC_CONTENT_CONTEXT_SAVELINKAS,
      IDC_CONTENT_CONTEXT_COPYLINKLOCATION,
      // Picture, video, sound, plugin
      IDC_CONTENT_CONTEXT_LOAD_IMAGE,
      IDC_CONTENT_CONTEXT_SAVEIMAGEAS,
      IDC_CONTENT_CONTEXT_COPYIMAGELOCATION,
      IDC_CONTENT_CONTEXT_COPYIMAGE,
      IDC_CONTENT_CONTEXT_OPENIMAGENEWTAB,
      IDC_CONTENT_CONTEXT_LOOP,
      IDC_CONTENT_CONTEXT_CONTROLS,
      IDC_CONTENT_CONTEXT_SAVEAVAS,
      IDC_CONTENT_CONTEXT_COPYAVLOCATION,
      IDC_CONTENT_CONTEXT_OPENAVNEWTAB,
      IDC_CONTENT_CONTEXT_SAVEPLUGINAS,
      IDC_CONTENT_CONTEXT_ROTATECW,
      IDC_CONTENT_CONTEXT_ROTATECCW,
      // Text
      IDC_CONTENT_CONTEXT_UNDO,
      IDC_CONTENT_CONTEXT_REDO,
      IDC_CONTENT_CONTEXT_CUT,
      IDC_CONTENT_CONTEXT_COPY,
      IDC_CONTENT_CONTEXT_PASTE,
      IDC_CONTENT_CONTEXT_PASTE_AND_MATCH_STYLE,
      IDC_CONTENT_CONTEXT_SELECTALL,
      IDC_CONTENT_CONTEXT_SEARCHWEBFOR,
      IDC_CONTENT_CONTEXT_GOTOURL,
      IDC_SPELLCHECK_MENU,
      IDC_SPELLCHECK_ADD_TO_DICTIONARY,
      IDC_CONTENT_CONTEXT_NO_SPELLING_SUGGESTIONS,
      IDC_CONTENT_CONTEXT_SPELLING_SUGGESTION,
      // Extensions and apps that are being written
      IDC_CONTENT_CONTEXT_RELOAD_PACKAGED_APP,
      IDC_CONTENT_CONTEXT_RESTART_PACKAGED_APP,
      IDC_CONTENT_CONTEXT_INSPECTBACKGROUNDPAGE,
  });
  return kOldItems.contains(id) || (id >= IDC_SPELLCHECK_SUGGESTION_0 &&
                                    id < IDC_SPELLCHECK_LANGUAGES_FIRST);
}

// Items of Chrome 47 and newer.
bool IsNewerItem(int id) {
  return id == IDC_CONTENT_CONTEXT_SEARCHWEBFORIMAGE ||
         id == IDC_CONTENT_CONTEXT_SEARCHLENSFORIMAGE ||
         id == IDC_WRITING_DIRECTION_MENU;
}

// Items of a page's own menu, and of extensions.
bool IsCustomItem(int id) {
  return (id >= IDC_CONTENT_CONTEXT_CUSTOM_FIRST &&
          id < IDC_EXTENSIONS_CONTEXT_CUSTOM_FIRST) ||
         (id >= IDC_EXTENSIONS_CONTEXT_CUSTOM_FIRST &&
          id < IDC_CONTENT_CONTEXT_OPENLINKNEWTAB);
}

bool IsSeparator(const ui::SimpleMenuModel& menu, size_t index) {
  return menu.GetTypeAt(index) == ui::MenuModel::TYPE_SEPARATOR;
}

// Puts an item right after another one, if both are there. Not for submenus and
// check marks.
void MoveAfter(ui::SimpleMenuModel& menu, int id, int other_id) {
  const std::optional<size_t> from = menu.GetIndexOfCommandId(id);
  if (!from || !menu.GetIndexOfCommandId(other_id)) {
    return;
  }
  const std::u16string label = menu.GetLabelAt(*from);
  menu.RemoveItemAt(*from);
  menu.InsertItemAt(*menu.GetIndexOfCommandId(other_id) + 1, id, label);
}

void RemoveSeparatorsBetween(ui::SimpleMenuModel& menu, int first, int last) {
  const std::optional<size_t> from = menu.GetIndexOfCommandId(first);
  const std::optional<size_t> to = menu.GetIndexOfCommandId(last);
  if (!from || !to) {
    return;
  }
  for (size_t i = *to; i > *from; --i) {
    if (IsSeparator(menu, i)) {
      menu.RemoveItemAt(i);
    }
  }
}

// No separators at the end or the start, or two in a row.
void RemoveDoubleSeparators(ui::SimpleMenuModel& menu) {
  for (size_t i = menu.GetItemCount(); i-- > 0;) {
    if (IsSeparator(menu, i) &&
        (i + 1 == menu.GetItemCount() || IsSeparator(menu, i + 1))) {
      menu.RemoveItemAt(i);
    }
  }
  if (menu.GetItemCount() && IsSeparator(menu, 0)) {
    menu.RemoveItemAt(0);
  }
}

void SetLabel(ui::SimpleMenuModel& menu, int id, int string_id) {
  if (const std::optional<size_t> index = menu.GetIndexOfCommandId(id)) {
    menu.SetLabel(*index, l10n_util::GetStringUTF16(string_id));
  }
}

// Chrome 5: AppendEditableItems()
void OrderEditableItems(ui::SimpleMenuModel& menu) {
  std::optional<size_t> cut = menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_CUT);
  if (!cut || !menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_PASTE)) {
    return;
  }
  // 156 leaves out some of them when a word is misspelled.
  if (!menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_UNDO)) {
    size_t index = *cut;
    menu.InsertItemWithStringIdAt(index++, IDC_CONTENT_CONTEXT_UNDO,
                                  IDS_CONTENT_CONTEXT_UNDO);
    menu.InsertItemWithStringIdAt(index++, IDC_CONTENT_CONTEXT_REDO,
                                  IDS_CONTENT_CONTEXT_REDO);
    menu.InsertSeparatorAt(index, ui::NORMAL_SEPARATOR);
  }

  if (const auto plain =
          menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_PASTE_AND_MATCH_STYLE);
      plain && !classic::Numbers().menu_has_plain_paste) {
    menu.RemoveItemAt(*plain);
  }
  if (const auto select_all =
          menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_SELECTALL)) {
    menu.RemoveItemAt(*select_all);
  }

  size_t index =
      menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_PASTE_AND_MATCH_STYLE)
          .value_or(*menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_PASTE)) +
      1;
  menu.InsertItemWithStringIdAt(index++, IDC_CONTENT_CONTEXT_DELETE,
                                IDS_CLASSIC_CONTEXT_DELETE);
  if (const auto spelling = menu.GetIndexOfCommandId(IDC_SPELLCHECK_MENU)) {
    index = *spelling + 1;
  }
  menu.InsertSeparatorAt(index++, ui::NORMAL_SEPARATOR);
  menu.InsertItemWithStringIdAt(index++, IDC_CONTENT_CONTEXT_SELECTALL,
                                IDS_CONTENT_CONTEXT_SELECTALL);
  menu.InsertSeparatorAt(index, ui::NORMAL_SEPARATOR);
  MoveAfter(menu, IDC_CONTENT_CONTEXT_SEARCHWEBFOR,
            IDC_CONTENT_CONTEXT_SELECTALL);
  MoveAfter(menu, IDC_CONTENT_CONTEXT_GOTOURL, IDC_CONTENT_CONTEXT_SELECTALL);
}

}  // namespace

void MakeClassicContextMenu(ui::SimpleMenuModel& menu,
                            const content::ContextMenuParams& params) {
  // Chrome 66's menu is today's without the items that came later.
  const bool is_newer = classic::Numbers().context_menu_is_newer;
  for (size_t i = menu.GetItemCount(); i-- > 0;) {
    if (IsSeparator(menu, i)) {
      continue;
    }
    const int id = menu.GetCommandIdAt(i);
    if (IsCustomItem(id)) {
      continue;
    }
    // "Print" was only for the whole page, later also for selected text.
    if (!(IsOldItem(id) || (is_newer && IsNewerItem(id)) ||
          (classic::Numbers().menu_has_cast && id == IDC_ROUTE_MEDIA)) ||
        (id == IDC_PRINT && !is_newer && !menu.GetIndexOfCommandId(IDC_SAVE_PAGE))) {
      menu.RemoveItemAt(i);
    } else {
      menu.SetIcon(i, ui::ImageModel());
    }
  }

  // Page
  MoveAfter(menu, IDC_ROUTE_MEDIA, IDC_PRINT);
  MoveAfter(
      menu, IDC_CONTENT_CONTEXT_TRANSLATE,
      menu.GetIndexOfCommandId(IDC_ROUTE_MEDIA) ? IDC_ROUTE_MEDIA : IDC_PRINT);
  if (is_newer) {
    // Chrome 47: the link's items in one block.
    if (!classic::Numbers().menu_has_cast) {
      RemoveSeparatorsBetween(menu, IDC_CONTENT_CONTEXT_OPENLINKNEWTAB,
                              IDC_CONTENT_CONTEXT_SAVELINKAS);
    }
    // Today it's Google Lens, if Google is the search engine.
    if (const std::optional<size_t> index =
            menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_SEARCHLENSFORIMAGE)) {
      menu.SetLabel(*index, l10n_util::GetStringFUTF16(
                                IDS_CONTENT_CONTEXT_SEARCHWEBFORIMAGE,
                                u"Google"));
    }
    RemoveDoubleSeparators(menu);
    return;
  }
  MoveAfter(menu, IDC_VIEW_SOURCE,
            menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_TRANSLATE)
                ? IDC_CONTENT_CONTEXT_TRANSLATE
                : IDC_PRINT);
  MoveAfter(menu, IDC_CLASSIC_VIEW_PAGE_INFO, IDC_VIEW_SOURCE);

  // Frame. Chrome 5: AppendFrameItems()
  MoveAfter(menu, IDC_CONTENT_CONTEXT_VIEWFRAMESOURCE,
            IDC_CONTENT_CONTEXT_RELOADFRAME);
  if (const std::optional<size_t> index =
          menu.GetIndexOfCommandId(IDC_CONTENT_CONTEXT_VIEWFRAMESOURCE)) {
    menu.InsertSeparatorAt(*index + 1, ui::NORMAL_SEPARATOR);
  }

  // Link
  RemoveSeparatorsBetween(menu, IDC_CONTENT_CONTEXT_OPENLINKNEWTAB,
                          IDC_CONTENT_CONTEXT_SAVELINKAS);

  // Picture, video, sound
  MoveAfter(menu, IDC_CONTENT_CONTEXT_COPYIMAGELOCATION,
            IDC_CONTENT_CONTEXT_SAVEIMAGEAS);
  MoveAfter(menu, IDC_CONTENT_CONTEXT_OPENIMAGENEWTAB,
            IDC_CONTENT_CONTEXT_COPYIMAGE);
  MoveAfter(menu, IDC_CONTENT_CONTEXT_OPENAVNEWTAB,
            IDC_CONTENT_CONTEXT_COPYAVLOCATION);

  // Text
  if (params.is_editable) {
    OrderEditableItems(menu);
  } else {
    RemoveSeparatorsBetween(menu, IDC_CONTENT_CONTEXT_COPY,
                            IDC_CONTENT_CONTEXT_SEARCHWEBFOR);
    RemoveSeparatorsBetween(menu, IDC_CONTENT_CONTEXT_COPY,
                            IDC_CONTENT_CONTEXT_GOTOURL);
  }

  // Names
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

  RemoveDoubleSeparators(menu);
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
