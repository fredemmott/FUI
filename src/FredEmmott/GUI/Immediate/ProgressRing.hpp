// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Widgets/ProgressRing.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/CaptionResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/ToolTipResultMixin.hpp>

#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"
#include "Result.hpp"

namespace FredEmmott::GUI::Immediate {

}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

struct IndeterminateProgressRingResultMixin {
  template <class Self>
  decltype(auto) Active(this Self&& self, const bool active) {
    widget_from_result<Widgets::ProgressRing>(self)->SetIsActive(active);
    return std::forward<Self>(self);
  }
};

}// namespace FredEmmott::GUI_detail::immediate_detail
namespace FredEmmott::GUI::Immediate {

inline Result<
  nullptr,
  void,
  GUI_detail::immediate_detail::IndeterminateProgressRingResultMixin,
  GUI_detail::immediate_detail::CaptionResultMixin,
  GUI_detail::immediate_detail::ToolTipResultMixin>
ProgressRing(const ID id = ID {std::source_location::current()}) {
  return {
    GUI_detail::immediate_detail::ChildlessWidget<Widgets::ProgressRing>(
      id, Widgets::ProgressRing::Kind::Indeterminate),
  };
}

inline Result<
  nullptr,
  void,
  GUI_detail::immediate_detail::CaptionResultMixin,
  GUI_detail::immediate_detail::ToolTipResultMixin>
ProgressRing(
  const float value,
  const float minimum = 0.0f,
  const float maximum = 100.0f,
  const ID id = ID {std::source_location::current()}) {
  const auto w = GUI_detail::immediate_detail::ChildlessWidget<Widgets::ProgressRing>(
    id, Widgets::ProgressRing::Kind::Determinate);
  w->SetRange(minimum, maximum);
  w->SetValue(value);
  return w;
}

}// namespace FredEmmott::GUI::Immediate