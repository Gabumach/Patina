// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/extensions/classic_extension_buttons.h"

#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "chrome/browser/ui/classic_era/theme_pictures.h"
#include "chrome/browser/ui/extensions/extensions_toolbar_view_model.h"
#include "chrome/browser/ui/toolbar/toolbar_action_view_model.h"
#include "chrome/browser/ui/toolbar/toolbar_actions_model.h"
#include "chrome/browser/ui/views/bookmarks/classic_bookmark_bar_parts.h"
#include "chrome/browser/ui/views/extensions/extensions_toolbar_desktop.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/controls/button/menu_button_controller.h"
#include "ui/views/controls/menu/menu_delegate.h"
#include "ui/views/controls/menu/menu_item_view.h"
#include "ui/views/controls/menu/menu_model_adapter.h"
#include "ui/views/controls/menu/menu_runner.h"

namespace {

// Chrome 5: kButtonSize in browser_actions_container.cc.
constexpr int kButtonSize = 29;

// From the grip's picture to the first button.
constexpr int kGripperRightGap = 2;

// Where the divider's line is. Chrome 5: kDividerVerticalPadding is 9 in a
// container as high as the toolbar, which is 3 here.
constexpr int kDividerWidth = 5;
constexpr int kDividerX = 4;
constexpr int kDividerVerticalPadding = 3;

// Chrome 5: Extension::kBrowserActionIconMaxSize.
constexpr gfx::Size kMenuIconSize(19, 19);

const gfx::ImageSkia& GetPicture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

}  // namespace

// ClassicExtensionsGripper ---------------------------------------------------

ClassicExtensionsGripper::ClassicExtensionsGripper(
    views::ResizeAreaDelegate* delegate)
    : views::ResizeArea(delegate) {}

ClassicExtensionsGripper::~ClassicExtensionsGripper() = default;

gfx::Size ClassicExtensionsGripper::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  return gfx::Size(classic::Numbers().extension_buttons_gap, kButtonSize);
}

void ClassicExtensionsGripper::OnPaint(gfx::Canvas* canvas) {
  views::ResizeArea::OnPaint(canvas);
  if (!classic::Numbers().extension_buttons_have_lines) {
    return;
  }
  const gfx::ImageSkia& picture = GetPicture(IDR_CLASSIC_RESIZE_GRIPPER);
  canvas->DrawImageInt(picture, width() - kGripperRightGap - picture.width(),
                       (height() - picture.height()) / 2 + 1);
}

BEGIN_METADATA(ClassicExtensionsGripper)
END_METADATA

// ClassicExtensionsDivider ---------------------------------------------------

ClassicExtensionsDivider::ClassicExtensionsDivider() = default;

ClassicExtensionsDivider::~ClassicExtensionsDivider() = default;

gfx::Size ClassicExtensionsDivider::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  return gfx::Size(
      classic::Numbers().extension_buttons_have_lines ? kDividerWidth : 0,
      kButtonSize);
}

void ClassicExtensionsDivider::OnPaint(gfx::Canvas* canvas) {
  if (classic::Numbers().extension_buttons_have_lines) {
    PaintClassicVerticalDivider(canvas, *this, kDividerX,
                                kDividerVerticalPadding);
  }
}

BEGIN_METADATA(ClassicExtensionsDivider)
END_METADATA

// ClassicExtensionsChevron ---------------------------------------------------

// Chrome 5: BrowserActionOverflowMenuController.
class ClassicExtensionsChevron::Menu : public views::MenuDelegate {
 public:
  Menu(ExtensionsToolbarDesktop* toolbar,
       std::vector<ToolbarActionsModel::ActionId> action_ids)
      : toolbar_(toolbar), action_ids_(std::move(action_ids)) {
    auto menu = std::make_unique<views::MenuItemView>(/*delegate=*/this);
    menu_ = menu.get();
    // 0 is the menu itself.
    for (int id = 1; id <= static_cast<int>(action_ids_.size()); ++id) {
      if (ToolbarActionViewModel* const action = GetAction(id)) {
        menu->AppendMenuItem(
            id, action->GetActionName(),
            action->GetIcon(toolbar_->GetCurrentWebContents(), kMenuIconSize));
      }
    }
    runner_ = std::make_unique<views::MenuRunner>(
        std::move(menu), views::MenuRunner::HAS_MNEMONICS);
  }

  void Run(ClassicExtensionsChevron* chevron) {
    runner_->RunMenuAt(
        chevron->GetWidget(),
        static_cast<views::MenuButtonController*>(chevron->button_controller()),
        chevron->GetAnchorBoundsInScreen(),
        views::MenuAnchorPosition::kTopRight, ui::mojom::MenuSourceType::kNone);
  }

  // views::MenuDelegate:
  bool IsCommandEnabled(int id) const override {
    ToolbarActionViewModel* const action = GetAction(id);
    return action && action->IsEnabled(toolbar_->GetCurrentWebContents());
  }

  std::u16string GetTooltipText(int id,
                                const gfx::Point& screen_loc) const override {
    ToolbarActionViewModel* const action = GetAction(id);
    return action ? action->GetTooltip(toolbar_->GetCurrentWebContents())
                  : std::u16string();
  }

  void ExecuteCommand(int id) override {
    if (ToolbarActionViewModel* const action = GetAction(id)) {
      action->ExecuteUserAction(
          ToolbarActionViewModel::InvocationSource::kMenuEntry);
    }
  }

  bool ShowContextMenu(views::MenuItemView* source,
                       int id,
                       const gfx::Point& p,
                       ui::mojom::MenuSourceType source_type) override {
    ToolbarActionViewModel* const action = GetAction(id);
    ui::MenuModel* const model =
        action ? action->GetContextMenu(extensions::ExtensionContextMenuModel::
                                            ContextMenuSource::kMenuItem)
               : nullptr;
    if (!model) {
      return false;
    }
    // The menu below closes with this one.
    context_menu_adapter_ = std::make_unique<views::MenuModelAdapter>(
        model, base::BindRepeating(&views::MenuItemView::Cancel,
                                   base::Unretained(menu_)));
    context_menu_runner_ = std::make_unique<views::MenuRunner>(
        context_menu_adapter_->CreateMenu(),
        views::MenuRunner::HAS_MNEMONICS | views::MenuRunner::IS_NESTED |
            views::MenuRunner::CONTEXT_MENU);
    context_menu_runner_->RunMenuAt(
        toolbar_->GetWidget(), nullptr, gfx::Rect(p, gfx::Size()),
        views::MenuAnchorPosition::kTopLeft, source_type);
    return true;
  }

 private:
  // Asks by name each time: an extension can go away while the menu is open.
  ToolbarActionViewModel* GetAction(int id) const {
    if (id < 1 || static_cast<size_t>(id) > action_ids_.size()) {
      return nullptr;
    }
    return toolbar_->GetToolbarViewModel()->GetActionModelForId(
        action_ids_[id - 1]);
  }

  const raw_ptr<ExtensionsToolbarDesktop> toolbar_;
  const std::vector<ToolbarActionsModel::ActionId> action_ids_;
  raw_ptr<views::MenuItemView, DanglingUntriaged> menu_;
  std::unique_ptr<views::MenuRunner> runner_;
  std::unique_ptr<views::MenuModelAdapter> context_menu_adapter_;
  std::unique_ptr<views::MenuRunner> context_menu_runner_;
};

ClassicExtensionsChevron::ClassicExtensionsChevron(
    ExtensionsToolbarDesktop* toolbar)
    : views::MenuButton(base::BindRepeating(&ClassicExtensionsChevron::ShowMenu,
                                            base::Unretained(this))),
      toolbar_(toolbar) {
  // The picture is the whole button.
  SetBorder(nullptr);
  views::InkDrop::Get(this)->SetMode(views::InkDropHost::InkDropMode::OFF);
  GetViewAccessibility().SetName(
      l10n_util::GetStringUTF16(IDS_CLASSIC_EXTENSIONS_CHEVRON));
}

ClassicExtensionsChevron::~ClassicExtensionsChevron() = default;

void ClassicExtensionsChevron::ShowMenu() {
  std::vector<ToolbarActionsModel::ActionId> hidden =
      toolbar_->GetHiddenClassicButtons();
  if (hidden.empty()) {
    return;
  }
  menu_ = std::make_unique<Menu>(toolbar_, std::move(hidden));
  menu_->Run(this);
}

gfx::Size ClassicExtensionsChevron::CalculatePreferredSize(
    const views::SizeBounds& available_size) const {
  return GetPicture(IDR_CLASSIC_EXTENSIONS_CHEVRON).size();
}

void ClassicExtensionsChevron::OnThemeChanged() {
  views::MenuButton::OnThemeChanged();
  auto set = [this](ButtonState state, int id) {
    SetImageModel(state, ui::ImageModel::FromImageSkia(
                             classic::GetWindowIcon(*this, id)));
  };
  set(STATE_NORMAL, IDR_CLASSIC_EXTENSIONS_CHEVRON);
  set(STATE_HOVERED, IDR_CLASSIC_EXTENSIONS_CHEVRON_H);
  set(STATE_PRESSED, IDR_CLASSIC_EXTENSIONS_CHEVRON_P);
}

BEGIN_METADATA(ClassicExtensionsChevron)
END_METADATA
