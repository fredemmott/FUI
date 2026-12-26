// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <optional>

#include "MenuFlyoutItem.hpp"

namespace FredEmmott::GUI::Widgets {

namespace menu_flyout_detail {

class State final : public Context {
 public:
  void SetActiveSubmenu(const Widget::id_type id) noexcept {
    mActiveSubmenu = id;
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

}// namespace menu_flyout_detail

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