// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "MenuFlyoutItem.hpp"

namespace FredEmmott::GUI::Widgets {

class ToggleMenuFlyoutItem final : public MenuFlyoutItem {
 public:
  explicit ToggleMenuFlyoutItem(Window*);

  using Widget::IsChecked;
  using Widget::SetIsChecked;

 protected:
  bool IsGlyphVisible() const noexcept override {
    return IsChecked();
  }
};

}// namespace FredEmmott::GUI::Widgets