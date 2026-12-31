// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "ButtonBase.hpp"

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;

ButtonBaseResult BeginButtonBase(const ID id) {
  const auto w = immediate_detail::BeginWidget<Widgets::ButtonBase>(id);
  return {w, w->ConsumeWasActivated()};
}

ButtonBaseResult BeginButtonBase(
  const StyleClass primaryStyleClass,
  const ImmutableStyle& style,
  const StyleClasses& styleClasses,
  const ID id) {
  const auto w = immediate_detail::BeginWidget<Widgets::ButtonBase>(
    id, primaryStyleClass, style, styleClasses);
  return {w, w->ConsumeWasActivated()};
}

}// namespace FredEmmott::GUI::Immediate