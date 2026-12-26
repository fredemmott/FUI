// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "AppBarSeparator.hpp"

#include <FredEmmott/GUI/StaticTheme/MenuFlyout.hpp>

namespace FredEmmott::GUI::Widgets {

namespace {
constexpr LiteralStyleClass AppBarSeparatorStyleClass {"AppBarSeparator"};

const ImmutableStyle& AppBarSeparatorStyle() {
  static const ImmutableStyle ret {
    Style()
      .AlignSelf(Align::Center)
      .BackgroundColor(StaticTheme::MenuFlyout::MenuFlyoutSeparatorBackground)
      .FlexGrow(0)
      .Height(24)
      .MarginLeft(8)
      .MarginRight(8)
      .Width(1),
  };
  return ret;
}
}// namespace

AppBarSeparator::AppBarSeparator(Window* const window)
  : Widget(window, AppBarSeparatorStyleClass, AppBarSeparatorStyle()) {}

AppBarSeparator::~AppBarSeparator() = default;

}// namespace FredEmmott::GUI::Widgets
