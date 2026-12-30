// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "FredEmmott/GUI/Immediate/Result.hpp"
#include "FredEmmott/GUI/Widgets/TextBox.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/CaptionResultMixin.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/ToolTipResultMixin.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"

namespace FredEmmott::GUI::Immediate {

inline void EndTextBox() {
  GUI_detail::immediate_detail::EndWidget<Widgets::TextBox>();
}

using TextBoxResult = Result<
  &EndTextBox,
  bool,
  GUI_detail::immediate_detail::CaptionResultMixin,
  GUI_detail::immediate_detail::ToolTipResultMixin>;

[[nodiscard]]
TextBoxResult TextBox(
  std::string* text,
  ID id = ID {std::source_location::current()});

}// namespace FredEmmott::GUI::Immediate
