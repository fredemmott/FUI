// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "Focusable.hpp"
#include "Widget.hpp"

namespace FredEmmott::GUI::Widgets {

class MenuFlyoutItem;

class MenuFlyout final : public Widget, public ISelectionContainer {
 public:
  MenuFlyout(
    Window*,
    StyleClass,
    const ImmutableStyle&,
    const StyleClasses& = {});

  [[nodiscard]]
  std::vector<ISelectionItem*> GetSelectionItems() const noexcept override;

  static void CloseForItem(MenuFlyoutItem*);
  void SetActiveSubmenu(Widget*);
  [[nodiscard]]
  Widget* GetActiveSubmenu() const noexcept;

 private:
  Widget* mActiveSubmenu {};
};

}// namespace FredEmmott::GUI::Widgets