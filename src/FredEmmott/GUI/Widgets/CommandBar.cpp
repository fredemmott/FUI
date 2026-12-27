// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "CommandBar.hpp"

#include <FredEmmott/GUI/StaticTheme/CommandBar.hpp>
#include <FredEmmott/GUI/StaticTheme/Common.hpp>
#include <FredEmmott/GUI/Widgets/AppBarButton.hpp>
#include <FredEmmott/GUI/Widgets/AppBarToggleButton.hpp>
#include <FredEmmott/GUI_detail/widget_detail/CommandBarContext.hpp>
#include <FredEmmott/GUI_detail/widget_detail.hpp>

namespace FredEmmott::GUI::Widgets {

namespace {
constexpr LiteralStyleClass CommandBarStyleClass {"CommandBar"};
constexpr LiteralStyleClass CommandBarOverflowOpenStyleClass {
  "CommandBar/OverflowOpen"};

const ImmutableStyle& DefaultCommandBarStyle() {
  using namespace StaticTheme::Common;
  using namespace StaticTheme::CommandBar;
  static const ImmutableStyle ret {
    Style()
      .AlignItems(Align::Stretch)
      .AlignSelf(Align::Stretch)
      .BackgroundColor(CommandBarBackground)
      .Color(CommandBarForeground)
      .FlexDirection(FlexDirection::Row)
      .MinHeight(AppBarThemeCompactHeight)
      .PaddingLeft(4)
      .And(
        CommandBarOverflowOpenStyleClass,
        Style()
          .BackgroundColor(CommandBarBackgroundOpen)
          .BorderColor(CommandBarBorderBrushOpen)
          .BorderRadius(ControlCornerRadius)
          .BorderWidth(CommandBarBorderThicknessOpen)),
  };
  return ret;
}
}// namespace

CommandBar::CommandBar(Window* const window)
  : Widget(window, CommandBarStyleClass, DefaultCommandBarStyle()) {}

CommandBar::~CommandBar() = default;

void CommandBar::SetLabelPosition(const LabelPosition value) {
  mLabelPosition = value;
}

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
  const auto context = GetContext<GUI_detail::widget_detail::CommandBarContext>();
  if (!context) {
    return;
  }

  const auto it = context->mOverflowActivations.find(
    GUI_detail::widget_detail::GetCommandBarCommandID(widget, this));
  if (it == context->mOverflowActivations.end()) {
    return;
  }
  const auto activation = it->second;
  context->mOverflowActivations.erase(it);
  if (activation) {
    widget->GetOrCreateContext<widget_detail::PopupAnchorContext>(nullptr)
      ->mNativePosition = *activation;
  }
  if (widget->HasFlyout()) {
    widget->GetOrCreateContext<widget_detail::PopupAnchorContext>(nullptr)
      ->mCloseRequests = context->mPopupCloseRequests;
  }
  widget->Invoke();
  if (!widget->HasFlyout()) {
    context->mPopupCloseRequests->mCloseParentPopupRequested = true;
    context->mPopupCloseRequests->mCloseAttachedPopupRequested = true;
  }
}

std::optional<bool> CommandBar::ConsumeAppBarToggleButtonOverflowState(
  AppBarToggleButton* const widget) {
  const auto context = GetContext<GUI_detail::widget_detail::CommandBarContext>();
  if (!context) {
    return std::nullopt;
  }

  const auto it = context->mOverflowToggleStates.find(
    GUI_detail::widget_detail::GetCommandBarCommandID(widget, this));
  if (it == context->mOverflowToggleStates.end()) {
    return std::nullopt;
  }
  const auto isOn = it->second;
  context->mOverflowToggleStates.erase(it);
  context->mPopupCloseRequests->mCloseParentPopupRequested = true;
  context->mPopupCloseRequests->mCloseAttachedPopupRequested = true;
  return isOn;
}

}// namespace FredEmmott::GUI::Widgets
