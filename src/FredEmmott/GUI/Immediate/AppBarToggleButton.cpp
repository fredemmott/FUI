// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "AppBarToggleButton.hpp"

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;

AppBarToggleButtonResult AppBarToggleButton(
  bool* const isOn,
  const std::string_view glyph,
  const std::string_view label,
  const ID id) {
  const auto widget
    = immediate_detail::ChildlessWidget<Widgets::AppBarToggleButton>(id);
  widget->SetGlyph(glyph);
  widget->SetLabel(label);

  bool changed = widget->ConsumeWasChanged();
  if (isOn && changed) {
    *isOn = widget->IsOn();
  }
  if (isOn) {
    widget->SetIsOn(*isOn);
  }

  return {widget, changed};
}

}// namespace FredEmmott::GUI::Immediate
