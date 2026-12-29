// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "ui/views/corewm/classic_tooltip_win.h"

#include "base/win/windows_version.h"
#include "ui/classic/look.h"

namespace views::corewm {

namespace {

// On Windows 7 there's nothing else, as before.
bool UseWindows() {
  return base::win::GetVersion() < base::win::Version::WIN8 ||
         classic::HasNativeTooltips();
}

}  // namespace

ClassicTooltipWin::ClassicTooltipWin(HWND parent)
    : windows_(parent), current_(&modern_) {}

ClassicTooltipWin::~ClassicTooltipWin() = default;

bool ClassicTooltipWin::HandleNotify(int w_param,
                                     NMHDR* l_param,
                                     LRESULT* l_result) {
  return windows_.HandleNotify(w_param, l_param, l_result);
}

base::WeakPtr<ClassicTooltipWin> ClassicTooltipWin::GetWeakPtr() {
  return weak_factory_.GetWeakPtr();
}

void ClassicTooltipWin::AddObserver(wm::TooltipObserver* observer) {
  modern_.AddObserver(observer);
}

void ClassicTooltipWin::RemoveObserver(wm::TooltipObserver* observer) {
  modern_.RemoveObserver(observer);
}

int ClassicTooltipWin::GetMaxWidth(const gfx::Point& location) const {
  const Tooltip& windows = windows_;
  const Tooltip& modern = modern_;
  return (UseWindows() ? windows : modern).GetMaxWidth(location);
}

void ClassicTooltipWin::SetMaxWidth(int width) {
  modern_.SetMaxWidth(width);
}

void ClassicTooltipWin::Update(aura::Window* window,
                               const std::u16string& tooltip_text,
                               const gfx::Point& position,
                               const TooltipTrigger trigger) {
  Tooltip* const now = UseWindows() ? static_cast<Tooltip*>(&windows_)
                                    : static_cast<Tooltip*>(&modern_);
  if (current_ != now) {
    current_->Hide();
    current_ = now;
  }
  current_->Update(window, tooltip_text, position, trigger);
}

void ClassicTooltipWin::Show() {
  current_->Show();
}

void ClassicTooltipWin::Hide() {
  current_->Hide();
}

bool ClassicTooltipWin::IsVisible() {
  return current_->IsVisible();
}

}  // namespace views::corewm
