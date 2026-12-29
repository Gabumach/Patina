// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef UI_VIEWS_COREWM_CLASSIC_TOOLTIP_WIN_H_
#define UI_VIEWS_COREWM_CLASSIC_TOOLTIP_WIN_H_

#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "ui/views/corewm/tooltip_aura.h"
#include "ui/views/corewm/tooltip_win.h"

namespace views::corewm {

// Windows' own tooltips or Chromium's, whatever classic::HasNativeTooltips()
// says when one appears.
class VIEWS_EXPORT ClassicTooltipWin : public Tooltip {
 public:
  explicit ClassicTooltipWin(HWND parent);
  ClassicTooltipWin(const ClassicTooltipWin&) = delete;
  ClassicTooltipWin& operator=(const ClassicTooltipWin&) = delete;
  ~ClassicTooltipWin() override;

  // See TooltipWin.
  bool HandleNotify(int w_param, NMHDR* l_param, LRESULT* l_result);

  base::WeakPtr<ClassicTooltipWin> GetWeakPtr();

  // Tooltip:
  void AddObserver(wm::TooltipObserver* observer) override;
  void RemoveObserver(wm::TooltipObserver* observer) override;
  int GetMaxWidth(const gfx::Point& location) const override;
  void SetMaxWidth(int width) override;
  void Update(aura::Window* window,
              const std::u16string& tooltip_text,
              const gfx::Point& position,
              const TooltipTrigger trigger) override;
  void Show() override;
  void Hide() override;
  bool IsVisible() override;

 private:
  TooltipWin windows_;
  TooltipAura modern_;
  // The one of these two that Update() was for.
  raw_ptr<Tooltip> current_;
  base::WeakPtrFactory<ClassicTooltipWin> weak_factory_{this};
};

}  // namespace views::corewm

#endif  // UI_VIEWS_COREWM_CLASSIC_TOOLTIP_WIN_H_
