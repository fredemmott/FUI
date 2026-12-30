// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "IPopupAnchor.hpp"
#include "MenuFlyoutItem.hpp"

namespace FredEmmott::GUI::Widgets {
class MenuFlyoutSubItem final : public MenuFlyoutItem, public IPopupAnchor {
 public:
  using MenuFlyoutItem::MenuFlyoutItem;

 protected:
  EventHandlerResult OnMouseHover(const MouseEvent&) override {
    Invoke();
    return EventHandlerResult::Default;
  }
};

}// namespace FredEmmott::GUI::Widgets