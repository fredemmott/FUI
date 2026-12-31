// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "Focusable.hpp"
#include "Widget.hpp"

namespace FredEmmott::GUI::Widgets {

class ButtonBase : public Widget, public IInvocable {
 public:
  ButtonBase(
    Window*,
    StyleClass primaryStyleClass,
    const ImmutableStyle&,
    const StyleClasses& = {});
  explicit ButtonBase(Window*);
  ~ButtonBase() override;

  void Invoke() override;

 protected:
  ComputedStyleFlags OnComputedStyleChange(const Style& style, StateFlags state)
    override;
};

}// namespace FredEmmott::GUI::Widgets