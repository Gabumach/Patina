// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_EXTENSIONS_CLASSIC_EXTENSION_BUTTONS_H_
#define CHROME_BROWSER_UI_VIEWS_EXTENSIONS_CLASSIC_EXTENSION_BUTTONS_H_

#include <memory>
#include <string>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/controls/button/menu_button.h"
#include "ui/views/controls/resize_area.h"
#include "ui/views/view.h"

class ExtensionsToolbarDesktop;

// What Chrome 5 and 25 had around the extensions' buttons in the toolbar
// (BrowserActionsContainer). extensions_toolbar_desktop.cc puts them together.
// 156 has a puzzle piece with a list instead.

// The grip in front of the buttons. Dragging it hides buttons or brings them
// back. Chrome 25 has no picture for it, there you grab the empty space.
class ClassicExtensionsGripper : public views::ResizeArea {
  METADATA_HEADER(ClassicExtensionsGripper, views::ResizeArea)

 public:
  explicit ClassicExtensionsGripper(views::ResizeAreaDelegate* delegate);
  ~ClassicExtensionsGripper() override;

  // views::ResizeArea:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  void OnPaint(gfx::Canvas* canvas) override;
};

// The line between the buttons and the page menu.
class ClassicExtensionsDivider : public views::View {
  METADATA_HEADER(ClassicExtensionsDivider, views::View)

 public:
  ClassicExtensionsDivider();
  ~ClassicExtensionsDivider() override;

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  void OnPaint(gfx::Canvas* canvas) override;
};

// The ">>" after the buttons, there only when some are hidden or don't fit. It
// opens a menu with those. A right click on one there opens its own menu.
class ClassicExtensionsChevron : public views::MenuButton {
  METADATA_HEADER(ClassicExtensionsChevron, views::MenuButton)

 public:
  explicit ClassicExtensionsChevron(ExtensionsToolbarDesktop* toolbar);
  ~ClassicExtensionsChevron() override;

  void ShowMenu();

  // views::MenuButton:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  void OnThemeChanged() override;

 private:
  class Menu;

  const raw_ptr<ExtensionsToolbarDesktop> toolbar_;
  std::unique_ptr<Menu> menu_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_EXTENSIONS_CLASSIC_EXTENSION_BUTTONS_H_
