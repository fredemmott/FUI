// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Widgets/Card.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>

namespace FredEmmott::GUI::Immediate {

inline void EndCard() {
  GUI_detail::immediate_detail::EndWidget<Widgets::Card>();
}

using CardResult = Result<&EndCard>;
inline CardResult BeginCard(ID id = ID {std::source_location::current()}) {
  return {GUI_detail::immediate_detail::BeginWidget<Widgets::Card>(ID {id})};
}

}// namespace FredEmmott::GUI::Immediate