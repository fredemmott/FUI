// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI_detail/immediate_detail/ScopeableResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/WidgetlessResultMixin.hpp>

#include "ID.hpp"
#include "Result.hpp"

namespace FredEmmott::GUI::Immediate {

void EndToolTip();

using ToolTipResult = Result<
  &EndToolTip,
  bool,
  GUI_detail::immediate_detail::WidgetlessResultMixin,
  GUI_detail::immediate_detail::ConditionallyScopeableResultMixin>;

[[nodiscard]]
ToolTipResult BeginToolTipForPreviousWidget(
  ID id = ID {std::source_location::current()});

}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;
[[nodiscard]]
ToolTipResult BeginToolTipForWidget(Widgets::Widget*, ID);

}// namespace FredEmmott::GUI_detail::immediate_detail
namespace FredEmmott::GUI::Immediate {

}// namespace FredEmmott::GUI::Immediate
