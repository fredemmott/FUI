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

}// namespace FredEmmott::GUI::Immediate
