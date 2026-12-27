// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <optional>

#include "MenuFlyoutItem.hpp"

namespace FredEmmott::GUI_detail::menu_flyout_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Widgets;

class State final : public Context {
 public:
  void SetActiveSubmenu(const Widget::id_type id) noexcept {
    mActiveSubmenu = id;
  }
  [[nodiscard]]
  std::optional<Widget::id_type> GetActiveSubmenu() const noexcept {
    return mActiveSubmenu;
  }
  [[nodiscard]]
  bool IsActiveSubmenu(const Widget::id_type id) const noexcept {
    return mActiveSubmenu == id;
  }
  void CloseSubmenu(const Widget::id_type id) noexcept {
    if (IsActiveSubmenu(id)) {
      mActiveSubmenu.reset();
    }
  }
  void CloseAllSubmenus() noexcept {
    mActiveSubmenu.reset();
  }

 private:
  std::optional<Widget::id_type> mActiveSubmenu;
};

}// namespace FredEmmott::GUI_detail::menu_flyout_detail

namespace FredEmmott::GUI::Widgets {
class MenuFlyoutSubItem final : public MenuFlyoutItem {
 public:
  using MenuFlyoutItem::MenuFlyoutItem;

 protected:
  EventHandlerResult OnMouseHover(const MouseEvent&) override {
    Invoke();
    return EventHandlerResult::Default;
  }
};

}// namespace FredEmmott::GUI::Widgets