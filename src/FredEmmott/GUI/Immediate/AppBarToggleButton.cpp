// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "AppBarToggleButton.hpp"

#include <FredEmmott/GUI/Widgets/CommandBar.hpp>

namespace FredEmmott::GUI::Immediate {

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
  } else if (isOn) {
    widget->SetIsOn(*isOn);
  }
  auto* const parentNode = immediate_detail::GetCurrentParentNode();
  auto* commandBar = dynamic_cast<Widgets::CommandBar*>(parentNode);
  if (!commandBar && parentNode) {
    commandBar = dynamic_cast<Widgets::CommandBar*>(
      parentNode->GetStructuralParentOrNull());
  }
  if (commandBar) {
    if (const auto overflowState
        = commandBar->ConsumeAppBarToggleButtonOverflowState(widget)) {
      changed = true;
      if (isOn) {
        *isOn = *overflowState;
      }
    }
  }
  if (isOn) {
    widget->SetIsOn(*isOn);
  }

  return {widget, changed};
}

}// namespace FredEmmott::GUI::Immediate
