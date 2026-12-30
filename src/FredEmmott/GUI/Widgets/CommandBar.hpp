// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <vector>

#include "CommandBarLabelPosition.hpp"
#include "Widget.hpp"

namespace FredEmmott::GUI::Widgets {

class CommandBarSecondaryItemsButton;

class CommandBar final : public Widget {
 public:
  explicit CommandBar(Window*);

  void SetLabelPosition(CommandBarLabelPosition);
  void SetLogicalChildren(const std::vector<Widget*>&);
  [[nodiscard]]
  CommandBarSecondaryItemsButton* GetSecondaryItemsButton() const noexcept {
    return mSecondaryItemsButton;
  }

 private:
  CommandBarLabelPosition mLabelPosition {CommandBarLabelPosition::Bottom};
  CommandBarSecondaryItemsButton* mSecondaryItemsButton {};
};

}// namespace FredEmmott::GUI::Widgets
