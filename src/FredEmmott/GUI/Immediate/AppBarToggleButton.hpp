// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/AppBarButton.hpp>
#include <FredEmmott/GUI/Widgets/AppBarToggleButton.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>

namespace FredEmmott::GUI::Immediate {

using AppBarToggleButtonResult = AppBarButtonResult;

[[nodiscard]]
AppBarToggleButtonResult AppBarToggleButton(
  bool* isOn,
  std::string_view glyph,
  std::string_view label,
  ID = ID {std::source_location::current()});

}// namespace FredEmmott::GUI::Immediate
