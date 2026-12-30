// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "MenuFlyout.hpp"

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

#include "FredEmmott/GUI/StaticTheme/MenuFlyout.hpp"
#include "FredEmmott/GUI/Widgets/MenuFlyout.hpp"
#include "FredEmmott/GUI/Widgets/MenuFlyoutItem.hpp"
#include "FredEmmott/GUI/Widgets/MenuFlyoutSubItem.hpp"
#include "FredEmmott/GUI/Widgets/PopupWindow.hpp"
#include "FredEmmott/GUI/Widgets/ToggleMenuFlyoutItem.hpp"
#include "FredEmmott/GUI/Windows/Win32Window.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/SelectionManager.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"
#include "PopupWindow.hpp"

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;

namespace {

constexpr LiteralStyleClass MenuFlyoutStyleClass {"MenuFlyout"};
constexpr LiteralStyleClass MenuFlyoutSeparatorStyleClass {
  "MenuFlyout/Separator"};
using MenuSelectionManager = immediate_detail::SelectionManager<
  std::optional<Widgets::Widget::id_type>>;

bool BeginMenuFlyoutImpl(const ID id, const Point initialPositionOffset) {
  auto* const anchor = immediate_detail::GetCurrentNode();
  if (!BeginBasicPopupWindow(initialPositionOffset, id)) {
    if (anchor) {
      Widgets::PopupWindow::CloseForAnchor(anchor);
    }
    return false;
  }

  immediate_detail::BeginWidget<Widgets::MenuFlyout>(
    ID {0}, MenuFlyoutStyleClass, StaticTheme::MenuFlyout::MenuFlyoutStyle());

  return true;
}

bool ConsumeAndCloseMenuFlyoutItem(Widgets::MenuFlyoutItem* const item) {
  const auto activated = item->ConsumeWasActivated();
  if (activated) {
    const auto isSubmenu
      = dynamic_cast<Widgets::MenuFlyoutSubItem*>(item) != nullptr;
    if (!isSubmenu) {
      item->Select();
    }
    if (!isSubmenu) {
      Widgets::MenuFlyout::CloseForItem(item);
    }
  }
  return activated;
}

}// namespace

MenuFlyoutResult BeginMenuFlyout(const ID id) {
  return BeginMenuFlyoutImpl(id, {});
}

void EndMenuFlyout() {
  auto* const menu
    = immediate_detail::GetCurrentParentNode<Widgets::MenuFlyout>();
  immediate_detail::EndWidget<Widgets::MenuFlyout>();

  auto& manager = MenuSelectionManager::Get(menu);
  const auto selectionItems = menu->GetSelectionItems();
  for (const auto item: selectionItems) {
    std::ignore = MenuSelectionManager::BeginItem(
      std::optional {item->GetWidget()->GetID()}, item, false);
  }
  const auto latestSelection = manager.BeginContainer(false);
  for (const auto item: selectionItems) {
    std::ignore = MenuSelectionManager::BeginItem(
      std::optional {item->GetWidget()->GetID()}, item);
  }
  manager.FinalizeKeys();

  std::vector<Widgets::MenuFlyoutItem*> menuItems;
  for (const auto selectionItem: selectionItems) {
    if (
      const auto item = dynamic_cast<Widgets::MenuFlyoutItem*>(
        selectionItem->GetWidget())) {
      menuItems.push_back(item);
    }
  }
  if (
    latestSelection
    && dynamic_cast<Widgets::MenuFlyoutItem*>(latestSelection->GetWidget())) {
    const auto selectedItem = static_cast<Widgets::MenuFlyoutItem*>(
      latestSelection->GetWidget());
    for (const auto item: menuItems) {
      item->SetIsHiddenBySelection(item != selectedItem);
    }
  }

  const bool hasGlyphColumn = std::ranges::any_of(
    menuItems, [](const auto item) { return item->HasGlyph(); });
  for (const auto item: menuItems) {
    item->SetGlyphColumnVisible(hasGlyphColumn);
  }

  const auto win32 = static_cast<Win32Window*>(immediate_detail::tWindow);

  EndBasicPopupWindow();

  const auto hwnd = win32->GetNativeHandle().mValue;
  const MARGINS margins {-1};
  DwmExtendFrameIntoClientArea(hwnd, &margins);
}

MenuFlyoutResult BeginMenuFlyout(bool* const open, const ID id) {
  FUI_ASSERT(open);
  if (!*open) {
    if (auto* const anchor = immediate_detail::GetCurrentNode()) {
      Widgets::PopupWindow::CloseForAnchor(anchor);
    }
    return false;
  }
  *open = BeginMenuFlyout(id);
  return *open;
}

MenuFlyoutSubItemResult BeginMenuFlyoutSubItem(
  const std::string_view glyph,
  const std::string_view label,
  const ID id) {
  const auto item
    = immediate_detail::ChildlessWidget<Widgets::MenuFlyoutSubItem>(id);
  item->SetGlyph(glyph);
  item->SetLabel(label);

  auto* const menu
    = immediate_detail::GetCurrentParentNode<Widgets::MenuFlyout>();
  if (item->ConsumeWasActivated()) {
    menu->SetActiveSubmenu(item);
  }
  if (menu->GetActiveSubmenu() != item) {
    return {item, false};
  }

  const auto popupID = ID {"MenuFlyoutSubItemPopup"}.Mixin(id);
  if (!BeginMenuFlyoutImpl(popupID, Point {item->GetSize().mWidth, 0})) {
    if (menu->GetActiveSubmenu() == item) {
      menu->SetActiveSubmenu(nullptr);
    }
    return {item, false};
  }

  return {item, true};
}

MenuFlyoutItemResult MenuFlyoutItem(
  const std::string_view glyph,
  const std::string_view label,
  const ID id) {
  const auto w = immediate_detail::ChildlessWidget<Widgets::MenuFlyoutItem>(id);
  w->SetGlyph(glyph);
  w->SetLabel(label);
  const auto activated = ConsumeAndCloseMenuFlyoutItem(w);
  return {w, activated};
}

ToggleMenuFlyoutItemResult ToggleMenuFlyoutItem(
  bool* const isChecked,
  const std::string_view label,
  const ID id) {
  const auto w
    = immediate_detail::ChildlessWidget<Widgets::ToggleMenuFlyoutItem>(id);
  auto checked = isChecked && *isChecked;
  const auto activated = ConsumeAndCloseMenuFlyoutItem(w);
  if (activated) {
    checked = !checked;
    if (isChecked) {
      *isChecked = checked;
    }
  }
  w->SetIsChecked(checked);
  w->SetLabel(label);
  return {w, activated};
}

void MenuFlyoutSeparator(const ID id) {
  immediate_detail::ChildlessWidget<Widgets::Widget>(
    id,
    MenuFlyoutSeparatorStyleClass,
    StaticTheme::MenuFlyout::MenuFlyoutSeparatorStyle());
}

}// namespace FredEmmott::GUI::Immediate
