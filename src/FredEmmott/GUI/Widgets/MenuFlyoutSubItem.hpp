// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "MenuFlyoutItem.hpp"
#include "PopupAnchor.hpp"

namespace FredEmmott::GUI::Widgets {
class MenuFlyoutSubItem final : public MenuFlyoutItem, public PopupAnchor {
 public:
  using MenuFlyoutItem::MenuFlyoutItem;

 protected:
  EventHandlerResult OnMouseHover(const MouseEvent&) override {
    Invoke();
    return EventHandlerResult::Default;
  }
};

}// namespace FredEmmott::GUI::Widgets