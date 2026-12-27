// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "AppBarSeparator.hpp"

#include <FredEmmott/GUI/StaticTheme/AppBarSeparator.hpp>

namespace FredEmmott::GUI::Widgets {

namespace {
constexpr LiteralStyleClass AppBarSeparatorStyleClass {"AppBarSeparator"};

const ImmutableStyle& AppBarSeparatorStyle() {
  using namespace StaticTheme::AppBarSeparator;
  static const ImmutableStyle ret {
    Style()
      .AlignSelf(Align::Stretch)
      .BackgroundColor(AppBarSeparatorForeground)
      .BorderRadius(AppBarSeparatorCornerRadius)
      .FlexGrow(0)
      .Margin(AppBarSeparatorMargin)
      .Width(AppBarSeparatorWidth),
  };
  return ret;
}
}// namespace

AppBarSeparator::AppBarSeparator(Window* const window)
  : Widget(window, AppBarSeparatorStyleClass, AppBarSeparatorStyle()) {}

AppBarSeparator::~AppBarSeparator() = default;

}// namespace FredEmmott::GUI::Widgets
