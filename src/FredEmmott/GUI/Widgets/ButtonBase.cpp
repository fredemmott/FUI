// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "ButtonBase.hpp"

namespace FredEmmott::GUI::Widgets {
namespace {
constexpr LiteralStyleClass ButtonBaseStyleClass {"ButtonBase"};
}

ButtonBase::ButtonBase(
  Window* const window,
  const StyleClass primaryStyleClass,
  const ImmutableStyle& style,
  const StyleClasses& classes)
  : Widget(
      window,
      primaryStyleClass,
      style,
      classes + PseudoClasses::ExplicitMouseButtonSink),
    IInvocable(this) {}

ButtonBase::ButtonBase(Window* const window)
  : ButtonBase(window, ButtonBaseStyleClass, ImmutableStyle {}) {}

ButtonBase::~ButtonBase() = default;

void ButtonBase::Invoke() {
  this->MarkActivated();
}

Widget::ComputedStyleFlags ButtonBase::OnComputedStyleChange(
  const Style& style,
  const StateFlags state) {
  return Widget::OnComputedStyleChange(style, state)
    | ComputedStyleFlags::InheritableActiveState
    | ComputedStyleFlags::InheritableHoverState;
}

}// namespace FredEmmott::GUI::Widgets