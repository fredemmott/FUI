// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "CommandBar.hpp"

#include <algorithm>

#include <FredEmmott/GUI/StaticTheme/CommandBar.hpp>
#include <FredEmmott/GUI/StaticTheme/Common.hpp>
#include <FredEmmott/GUI/Widgets/AppBarButton.hpp>
#include <FredEmmott/GUI/Widgets/CommandBarSecondaryItemsButton.hpp>
#include <FredEmmott/GUI/Widgets/PopupWindow.hpp>

namespace FredEmmott::GUI::Widgets {

namespace {
constexpr LiteralStyleClass CommandBarStyleClass {"CommandBar"};
constexpr LiteralStyleClass CommandBarMenuOpenStyleClass {
  "CommandBar/MenuOpen"};

const ImmutableStyle& DefaultCommandBarStyle() {
  using namespace StaticTheme::Common;
  using namespace StaticTheme::CommandBar;
  static const ImmutableStyle ret {
    Style()
      .AlignItems(Align::Stretch)
      .AlignSelf(Align::Stretch)
      .BackgroundColor(CommandBarBackground)
      .BorderColor(Colors::Transparent)
      .BorderWidth(CommandBarBorderThicknessOpen)
      .Color(CommandBarForeground)
      .FlexDirection(FlexDirection::Row)
      .MinHeight(AppBarThemeCompactHeight)
      .PaddingLeft(4)
      .And(
        CommandBarMenuOpenStyleClass,
        Style()
          .BackgroundColor(CommandBarBackgroundOpen)
          .BorderColor(CommandBarBorderBrushOpen)
          .BorderRadius(ControlCornerRadius)),
  };
  return ret;
}

void ApplyCommandBarState(
  Widget* const widget,
  const CommandBarLabelPosition labelPosition,
  const bool isOpen) {
  if (auto* const button = dynamic_cast<AppBarButton*>(widget)) {
    button->SetLabelPosition(labelPosition);
    button->SetCommandBarIsOpen(isOpen);
  }
  for (auto* const child: widget->GetLogicalChildren()) {
    ApplyCommandBarState(child, labelPosition, isOpen);
  }
}

}// namespace

CommandBar::CommandBar(Window* const window)
  : Widget(window, CommandBarStyleClass, DefaultCommandBarStyle()),
    mSecondaryItemsButton(new CommandBarSecondaryItemsButton(window)) {
  this->SetStructuralChildren({mSecondaryItemsButton});
}

void CommandBar::SetLabelPosition(const CommandBarLabelPosition value) {
  mLabelPosition = value;
  const auto isOpen = mSecondaryItemsButton->IsMenuOpen();
  for (auto* const child: GetLogicalChildren()) {
    ApplyCommandBarState(child, value, isOpen);
  }
}

void CommandBar::SetLogicalChildren(const std::vector<Widget*>& children) {
  const bool hasSecondaryItemsButton
    = std::ranges::find(children, mSecondaryItemsButton) != children.end();
  if (hasSecondaryItemsButton) {
    mSecondaryItemsButton->SetMutableStyles(Style {});
  } else {
    if (mSecondaryItemsButton->IsMenuOpen()) {
      PopupWindow::CloseForAnchor(mSecondaryItemsButton);
    }
    mSecondaryItemsButton->SetMenuOpen(false);
    static_cast<void>(mSecondaryItemsButton->ConsumeWasActivated());
    mSecondaryItemsButton->SetMutableStyles(
      Style().Display(Display::None));
  }

  auto logicalChildren = children;
  if (!hasSecondaryItemsButton) {
    logicalChildren.push_back(mSecondaryItemsButton);
  }
  Widget::SetLogicalChildren(logicalChildren);

  const auto isOpen = mSecondaryItemsButton->IsMenuOpen();
  this->ToggleStyleClass(CommandBarMenuOpenStyleClass, isOpen);
  for (auto* const child: logicalChildren) {
    ApplyCommandBarState(child, mLabelPosition, isOpen);
  }
}

}// namespace FredEmmott::GUI::Widgets
