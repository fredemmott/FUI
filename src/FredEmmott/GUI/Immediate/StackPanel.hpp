// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Widgets/StackPanel.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>

#include "Result.hpp"

namespace FredEmmott::GUI::Immediate {

inline void EndStackPanel() {
  GUI_detail::immediate_detail::EndWidget<Widgets::StackPanel>();
}

inline void EndVStackPanel() {
  EndStackPanel();
}

inline void EndHStackPanel() {
  EndStackPanel();
}

using HStackPanelResult = Result<&EndHStackPanel>;
inline HStackPanelResult BeginHStackPanel(
  ID id = ID {std::source_location::current()}) {
  using Widgets::StackPanel;
  return {
    GUI_detail::immediate_detail::BeginWidget<StackPanel>(
      id, Orientation::Horizontal)};
}

using VStackPanelResult = Result<&EndVStackPanel>;
inline VStackPanelResult BeginVStackPanel(
  ID id = ID {std::source_location::current()}) {
  using Widgets::StackPanel;
  return {GUI_detail::immediate_detail::BeginWidget<StackPanel>(
    id, Orientation::Vertical)};
}

}// namespace FredEmmott::GUI::Immediate