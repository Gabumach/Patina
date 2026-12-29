// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/controls/classic_tabs.h"

#include <algorithm>
#include <utility>

#include "base/functional/bind.h"
#include "build/build_config.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/events/event.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/text_utils.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/focus_ring.h"

#if BUILDFLAG(IS_WIN)
#include <windows.h>

#include <vssym32.h>

#include "ui/views/win/classic_theme_part.h"
#endif

namespace {

// Windows', measured in a picture of the real ones.
constexpr int kTabHeight = 22;
constexpr int kTabPadding = 15;

// Chrome 47: tabbed_pane.cc.
constexpr int kFlatTabPadding = 21;
constexpr int kFlatTabVerticalPadding = 9;
constexpr int kFlatTabMinWidth = 54;
constexpr int kFlatTabsX = 9;
constexpr SkColor kFlatLineColor = SkColorSetRGB(0xC8, 0xC8, 0xC8);
constexpr SkColor kFlatTextColor = SkColorSetRGB(0x64, 0x64, 0x64);

gfx::FontList GetBoldFont() {
  return gfx::FontList().DeriveWithWeight(gfx::Font::Weight::BOLD);
}

}  // namespace

// The selected one is bigger and lies over the others.
class ClassicTabButton : public views::Button {
  METADATA_HEADER(ClassicTabButton, views::Button)

 public:
  ClassicTabButton(base::RepeatingClosure select,
                   base::RepeatingCallback<void(int)> move,
                   const std::u16string& title,
                   bool is_flat)
      : views::Button(std::move(select)),
        move_(std::move(move)),
        title_(title),
        is_flat_(is_flat) {
    GetViewAccessibility().SetRole(ax::mojom::Role::kTab);
    GetViewAccessibility().SetName(title);
    // Windows' dots instead, see below.
    views::FocusRing::Get(this)->SetHasFocusPredicate(
        base::BindRepeating([](const views::View*) { return false; }));
  }

  int GetTabWidth() const {
    return is_flat_
               ? std::max(kFlatTabMinWidth,
                          gfx::GetStringWidth(title_, GetBoldFont()) +
                              kFlatTabPadding)
               : gfx::GetStringWidth(title_, gfx::FontList()) + kTabPadding;
  }

  void SetSelected(bool selected) {
    selected_ = selected;
    GetViewAccessibility().SetIsSelected(selected);
    // Tab goes to the open one, the arrows to the others.
    SetFocusBehavior(selected ? FocusBehavior::ALWAYS : FocusBehavior::NEVER);
    SchedulePaint();
  }

  // views::Button:
  void StateChanged(ButtonState old_state) override { SchedulePaint(); }
  void OnFocus() override {
    views::Button::OnFocus();
    SchedulePaint();
  }
  void OnBlur() override {
    views::Button::OnBlur();
    SchedulePaint();
  }
  bool OnKeyPressed(const ui::KeyEvent& event) override {
    if (event.key_code() == ui::VKEY_LEFT ||
        event.key_code() == ui::VKEY_RIGHT) {
      move_.Run(event.key_code() == ui::VKEY_RIGHT ? 1 : -1);
      return true;
    }
    return views::Button::OnKeyPressed(event);
  }
  void PaintButtonContents(gfx::Canvas* canvas) override {
    const bool is_hot =
        GetState() == STATE_HOVERED || GetState() == STATE_PRESSED;
#if BUILDFLAG(IS_WIN)
    if (!is_flat_) {
      views::PaintClassicThemePart(canvas, GetLocalBounds(), L"Tab",
                                   TABP_TABITEM,
                                   selected_ ? TIS_SELECTED
                                   : is_hot  ? TIS_HOT
                                             : TIS_NORMAL);
    }
    if (selected_ && HasFocus()) {
      gfx::Rect dots = GetLocalBounds();
      dots.Inset(3);
      views::PaintClassicFocusRect(canvas, dots);
    }
#endif
    canvas->DrawStringRectWithFlags(
        title_, is_flat_ && selected_ ? GetBoldFont() : gfx::FontList(),
        is_flat_ && !selected_ && !is_hot ? kFlatTextColor : SK_ColorBLACK,
        GetLocalBounds(), gfx::Canvas::TEXT_ALIGN_CENTER);
  }

 private:
  base::RepeatingCallback<void(int)> move_;
  const std::u16string title_;
  const bool is_flat_;
  bool selected_ = false;
};

BEGIN_METADATA(ClassicTabButton)
END_METADATA

ClassicTabs::ClassicTabs(base::RepeatingCallback<void(size_t)> selected)
    : is_flat_(classic::Numbers().dialogs_are_flat),
      selected_callback_(std::move(selected)) {}

ClassicTabs::~ClassicTabs() = default;

void ClassicTabs::AddPage(const std::u16string& title,
                          std::unique_ptr<views::View> page) {
  const size_t index = tabs_.size();
  pages_.push_back(AddChildView(std::move(page)));
  tabs_.push_back(AddChildView(std::make_unique<ClassicTabButton>(
      base::BindRepeating(&ClassicTabs::Select, base::Unretained(this), index),
      base::BindRepeating(&ClassicTabs::Move, base::Unretained(this)), title,
      is_flat_)));
}

void ClassicTabs::Select(size_t index) {
  selected_ = index;
  for (size_t i = 0; i < tabs_.size(); ++i) {
    tabs_[i]->SetSelected(i == index);
    pages_[i]->SetVisible(i == index);
  }
  // Over its neighbours.
  ReorderChildView(tabs_[index], children().size());
  InvalidateLayout();
  SchedulePaint();
  selected_callback_.Run(index);
}

void ClassicTabs::Move(int by) {
  const int next = static_cast<int>(selected_) + by;
  if (next >= 0 && next < static_cast<int>(tabs_.size())) {
    Select(next);
    tabs_[next]->RequestFocus();
  }
}

views::View* ClassicTabs::GetSelectedTab() {
  return tabs_[selected_];
}

int ClassicTabs::GetTabHeight() const {
  return is_flat_ ? gfx::FontList().GetHeight() + kFlatTabVerticalPadding
                  : kTabHeight;
}

gfx::Size ClassicTabs::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  gfx::Size size;
  for (const views::View* page : pages_) {
    size.SetToMax(page->GetPreferredSize({}));
  }
  size.Enlarge(0, GetTabHeight());
  return size;
}

void ClassicTabs::Layout(PassKey) {
  const int tab_height = GetTabHeight();
  int x = is_flat_ ? kFlatTabsX : 2;
  for (size_t i = 0; i < tabs_.size(); ++i) {
    const int tab_width = tabs_[i]->GetTabWidth();
    gfx::Rect bounds(x, 0, tab_width, tab_height);
    if (!is_flat_) {
      bounds.Inset(gfx::Insets::TLBR(2, 0, 0, 0));
      if (i == selected_) {
        bounds.Outset(gfx::Outsets::TLBR(2, 2, 1, 2));
      }
    }
    tabs_[i]->SetBoundsRect(bounds);
    x += tab_width;
  }
  for (views::View* page : pages_) {
    page->SetBounds(0, tab_height, width(), height() - tab_height);
  }
}

void ClassicTabs::OnPaint(gfx::Canvas* canvas) {
  const int tab_height = GetTabHeight();
  if (!is_flat_) {
#if BUILDFLAG(IS_WIN)
    views::PaintClassicThemePart(
        canvas, gfx::Rect(0, tab_height, width(), height() - tab_height),
        L"Tab", TABP_PANE, 0);
#endif
    return;
  }
  // A line below the tabs that goes around the selected one.
  const gfx::Rect tab = tabs_[selected_]->GetMirroredBounds();
  const int y = tab_height - 1;
  canvas->FillRect(gfx::Rect(0, y, tab.x() + 1, 1), kFlatLineColor);
  canvas->FillRect(gfx::Rect(tab.right() - 1, y, width() - tab.right() + 1, 1),
                   kFlatLineColor);
  canvas->FillRect(gfx::Rect(tab.x(), 0, tab.width(), 1), kFlatLineColor);
  canvas->FillRect(gfx::Rect(tab.x(), 0, 1, tab_height), kFlatLineColor);
  canvas->FillRect(gfx::Rect(tab.right() - 1, 0, 1, tab_height),
                   kFlatLineColor);
}

BEGIN_METADATA(ClassicTabs)
END_METADATA
