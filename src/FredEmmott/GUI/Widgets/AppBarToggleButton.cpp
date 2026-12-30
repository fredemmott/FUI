// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "AppBarToggleButton.hpp"

namespace FredEmmott::GUI::Widgets {

AppBarToggleButton::AppBarToggleButton(Window* const window)
  : AppBarButton(window), IToggleable(this) {
  this->SetIsToggleButton();
}

AppBarToggleButton::~AppBarToggleButton() = default;

bool AppBarToggleButton::IsOn() const noexcept {
  return IsChecked();
}

void AppBarToggleButton::SetIsOn(const bool value) noexcept {
  SetIsChecked(value);
}

void AppBarToggleButton::Toggle() {
  SetIsOn(!IsOn());
  mWasChanged = true;
}

void AppBarToggleButton::Invoke() {
  Toggle();
}

}// namespace FredEmmott::GUI::Widgets
