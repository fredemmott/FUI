// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "MenuFlyout.hpp"

#include <FredEmmott/GUI_detail/widget_detail.hpp>
#include <utility>

#include "FredEmmott/GUI/Window.hpp"
#include "MenuFlyoutItem.hpp"
#include "PopupWindow.hpp"

namespace FredEmmott::GUI::Widgets {
namespace {

void AppendMenuFlyoutItems(
  std::vector<ISelectionItem*>& out,
  Widget* const widget) {
  if (const auto item = dynamic_cast<ISelectionItem*>(widget)) {
    out.push_back(item);
    return;
  }
  if (!dynamic_cast<GUI_detail::widget_detail::IMetaContainer*>(widget)) {
    return;
  }
  for (const auto child: widget->GetLogicalChildren()) {
    AppendMenuFlyoutItems(out, child);
  }
}

bool IsMenuFlyoutWindow(Window* const window) {
  if (!window) {
    return false;
  }
  const auto root = window->GetRootWidget();
  if (dynamic_cast<MenuFlyout*>(root)) {
    return true;
  }
  for (auto&& child: root->GetLogicalChildren()) {
    if (dynamic_cast<MenuFlyout*>(child)) {
      return true;
    }
  }
  return false;
}

}// namespace

MenuFlyout::MenuFlyout(
  Window* const window,
  const StyleClass primaryClass,
  const ImmutableStyle& style,
  const StyleClasses& styleClasses)
  : Widget(window, primaryClass, style, styleClasses),
    ISelectionContainer(this) {}

std::vector<ISelectionItem*> MenuFlyout::GetSelectionItems() const noexcept {
  std::vector<ISelectionItem*> ret;
  for (const auto child: GetLogicalChildren()) {
    AppendMenuFlyoutItems(ret, child);
  }
  return ret;
}

void MenuFlyout::CloseForItem(MenuFlyoutItem* const item) {
  auto* window = item ? item->GetOwnerWindow() : nullptr;
  while (IsMenuFlyoutWindow(window)) {
    auto* const parent = window->GetParentWindow();
    window->Close();
    window = parent;
  }
}

void MenuFlyout::SetActiveSubmenu(Widget* const submenu) {
  if (mActiveSubmenu == submenu) {
    return;
  }
  if (const auto previous = std::exchange(mActiveSubmenu, submenu)) {
    PopupWindow::CloseForAnchor(previous);
  }
}

Widget* MenuFlyout::GetActiveSubmenu() const noexcept {
  return mActiveSubmenu;
}

}// namespace FredEmmott::GUI::Widgets