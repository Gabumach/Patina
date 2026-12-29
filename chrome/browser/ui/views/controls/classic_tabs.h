// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_CONTROLS_CLASSIC_TABS_H_
#define CHROME_BROWSER_UI_VIEWS_CONTROLS_CLASSIC_TABS_H_

#include <stddef.h>

#include <memory>
#include <string>
#include <vector>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"

class ClassicTabButton;

// The tabs in a window, with their pages below: Windows' own (SysTabControl32),
// or if dialogs are flat, the ones of Chrome 47 (views::TabbedPane).
class ClassicTabs : public views::View {
  METADATA_HEADER(ClassicTabs, views::View)

 public:
  // `selected` runs with the number of the tab whenever one is selected.
  explicit ClassicTabs(base::RepeatingCallback<void(size_t)> selected);
  ~ClassicTabs() override;

  // Nothing is selected until Select().
  void AddPage(const std::u16string& title, std::unique_ptr<views::View> page);
  void Select(size_t index);

  size_t selected() const { return selected_; }
  views::View* GetSelectedTab();
  const std::vector<raw_ptr<views::View>>& pages() const { return pages_; }

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  void Layout(PassKey) override;
  void OnPaint(gfx::Canvas* canvas) override;

 private:
  void Move(int by);
  int GetTabHeight() const;

  const bool is_flat_;
  base::RepeatingCallback<void(size_t)> selected_callback_;
  std::vector<raw_ptr<ClassicTabButton>> tabs_;
  std::vector<raw_ptr<views::View>> pages_;
  size_t selected_ = 0;
};

#endif  // CHROME_BROWSER_UI_VIEWS_CONTROLS_CLASSIC_TABS_H_
