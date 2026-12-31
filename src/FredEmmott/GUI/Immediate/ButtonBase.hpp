// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/Button.hpp>
#include <FredEmmott/GUI/Widgets/ButtonBase.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>

namespace FredEmmott::GUI::Immediate {

inline void EndButtonBase() {
  GUI_detail::immediate_detail::EndWidget<Widgets::ButtonBase>();
}

using ButtonBaseResult = ButtonResult<&EndButtonBase, bool>;

[[nodiscard]]
ButtonBaseResult BeginButtonBase(ID = ID {std::source_location::current()});

[[nodiscard]]
ButtonBaseResult BeginButtonBase(
  StyleClass primaryStyleClass,
  const ImmutableStyle& style,
  const StyleClasses& styleClasses = {},
  ID = ID {std::source_location::current()});

}// namespace FredEmmott::GUI::Immediate