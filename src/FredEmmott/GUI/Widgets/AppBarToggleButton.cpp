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
  return this->IsChecked();
}

void AppBarToggleButton::SetIsOn(const bool value) noexcept {
  if (value == this->IsOn()) {
    return;
  }
  this->SetIsChecked(value);
}

void AppBarToggleButton::Toggle() {
  this->SetIsOn(!this->IsOn());
  mWasChanged = true;
}

void AppBarToggleButton::Invoke() {
  this->Toggle();
  AppBarButton::Invoke();
}

Widget::EventHandlerResult AppBarToggleButton::OnClick(const MouseEvent& event) {
  if (
    event.Get<MouseEvent::ButtonReleaseEvent>().mReleasedButtons
    == MouseButtons::Left) {
    this->Toggle();
  }
  return Widget::OnClick(event);
}

}// namespace FredEmmott::GUI::Widgets
