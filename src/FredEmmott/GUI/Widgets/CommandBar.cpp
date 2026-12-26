// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "CommandBar.hpp"

#include <FredEmmott/GUI/StaticTheme/CommandBar.hpp>
#include <FredEmmott/GUI/Widgets/AppBarButton.hpp>
#include <FredEmmott/GUI/Widgets/AppBarToggleButton.hpp>
#include <FredEmmott/GUI/detail/Widget/CommandBarContext.hpp>

namespace FredEmmott::GUI::Widgets {

namespace {
constexpr LiteralStyleClass CommandBarStyleClass {"CommandBar"};
constexpr LiteralStyleClass CommandBarOverflowOpenStyleClass {
  "CommandBar/OverflowOpen"};

const ImmutableStyle& DefaultCommandBarStyle() {
  using namespace StaticTheme::CommandBar;
  static const ImmutableStyle ret {
    Style()
      .AlignItems(Align::Stretch)
      .AlignSelf(Align::Stretch)
      .BackgroundColor(CommandBarBackground)
      .Color(CommandBarForeground)
      .FlexDirection(FlexDirection::Row)
      .MaxHeight(AppBarThemeMinHeight)
      .MinHeight(AppBarThemeCompactHeight)
      .PaddingLeft(4)
      .And(
        CommandBarOverflowOpenStyleClass,
        Style().BackgroundColor(CommandBarBackgroundOpen)),
  };
  return ret;
}
}// namespace

CommandBar::CommandBar(Window* const window)
  : Widget(window, CommandBarStyleClass, DefaultCommandBarStyle()) {}

CommandBar::~CommandBar() = default;

std::optional<float> CommandBar::GetMaxWidthOverride() const {
  const auto maxWidth = GetMutableStyles().MaxWidth();
  if (!maxWidth.has_value()) {
    return std::nullopt;
  }
  return maxWidth.value();
}

void CommandBar::SetIsOverflowOpen(const bool value) {
  this->ToggleStyleClass(CommandBarOverflowOpenStyleClass, value);
}

void CommandBar::InvokeAppBarButtonIfOverflowActivated(
  AppBarButton* const widget) {
  const auto context = GetContext<detail::CommandBarContext>();
  if (!context) {
    return;
  }

  const auto it = context->mOverflowActivations.find(widget->GetID());
  if (it == context->mOverflowActivations.end()) {
    return;
  }
  context->mOverflowActivations.erase(it);
  widget->Invoke();
  context->mClosePopupRequested = true;
}

std::optional<bool> CommandBar::ConsumeAppBarToggleButtonOverflowState(
  AppBarToggleButton* const widget) {
  const auto context = GetContext<detail::CommandBarContext>();
  if (!context) {
    return std::nullopt;
  }

  const auto it = context->mOverflowToggleStates.find(widget->GetID());
  if (it == context->mOverflowToggleStates.end()) {
    return std::nullopt;
  }
  const auto isOn = it->second;
  context->mOverflowToggleStates.erase(it);
  context->mClosePopupRequested = true;
  return isOn;
}

}// namespace FredEmmott::GUI::Widgets
