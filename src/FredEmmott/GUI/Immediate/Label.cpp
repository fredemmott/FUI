// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "Label.hpp"

#include <FredEmmott/GUI/Widgets/Label.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>

#include "Button.hpp"

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;

LabelResult Label(const std::string_view text, const ID id) {
  using Widgets::Label;
  using namespace immediate_detail;

  const auto label = ChildlessWidget<Label>(id);
  label->SetText(text);
  return {label};
}
}// namespace FredEmmott::GUI::Immediate
