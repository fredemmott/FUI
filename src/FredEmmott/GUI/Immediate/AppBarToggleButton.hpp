// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/AppBarButton.hpp>
#include <FredEmmott/GUI/Widgets/AppBarToggleButton.hpp>
#include <FredEmmott/GUI/detail/immediate/Widget.hpp>

namespace FredEmmott::GUI::Immediate {

using AppBarToggleButtonResult = Result<
  nullptr,
  bool,
  immediate_detail::ToolTipResultMixin,
  immediate_detail::AppBarButtonResultMixin>;

[[nodiscard]]
AppBarToggleButtonResult AppBarToggleButton(
  bool* isOn,
  std::string_view glyph,
  std::string_view label,
  ID = ID {std::source_location::current()});

[[nodiscard]]
inline MenuFlyoutResult BeginAppBarFlyoutButtonToggleButton(
  bool* isOn,
  const std::string_view glyph,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  return BeginAppBarFlyoutButton(AppBarToggleButton(isOn, glyph, label, id));
}

[[nodiscard]]
inline MenuFlyoutResult BeginAppBarFlyoutButtonToggleButton(
  bool* isOn,
  bool* open,
  const std::string_view glyph,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  return BeginAppBarFlyoutButton(
    AppBarToggleButton(isOn, glyph, label, id), open);
}

}// namespace FredEmmott::GUI::Immediate
