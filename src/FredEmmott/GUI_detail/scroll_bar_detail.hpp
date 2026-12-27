// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "FredEmmott/GUI/StaticTheme/ScrollBar.hpp"
#include "FredEmmott/GUI/StyleTransition.hpp"

namespace FredEmmott::GUI_detail::scroll_bar_detail {
constexpr auto ContractAnimation
  = FredEmmott::GUI::CubicBezierStyleTransition(
    FredEmmott::GUI::StaticTheme::ScrollBar::ScrollBarContractBeginTime,
    FredEmmott::GUI::StaticTheme::ScrollBar::ScrollBarOpacityChangeDuration,
    FredEmmott::GUI::StaticTheme::Common::ControlFastOutSlowInKeySpline);
constexpr auto ExpandAnimation = FredEmmott::GUI::CubicBezierStyleTransition(
  FredEmmott::GUI::StaticTheme::ScrollBar::ScrollBarExpandBeginTime,
  FredEmmott::GUI::StaticTheme::ScrollBar::ScrollBarOpacityChangeDuration,
  FredEmmott::GUI::StaticTheme::Common::ControlFastOutSlowInKeySpline);
}// namespace FredEmmott::GUI_detail::scroll_bar_detail