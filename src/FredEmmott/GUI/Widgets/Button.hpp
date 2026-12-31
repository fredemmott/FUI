// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "ButtonBase.hpp"

namespace FredEmmott::GUI::Widgets {

class Button : public ButtonBase {
 public:
  explicit Button(Window*);
  ~Button() override;

  static ImmutableStyle MakeImmutableStyle(const Style& mixin);
};

}// namespace FredEmmott::GUI::Widgets
