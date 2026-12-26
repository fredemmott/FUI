// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "ToggleMenuFlyoutItem.hpp"

#include "FredEmmott/GUI/StaticTheme/Generic.hpp"
#include "FredEmmott/GUI/StaticTheme/MenuFlyout.hpp"
#include "FredEmmott/GUI/StaticTheme/detail/NavigationView.handwritten.hpp"

namespace FredEmmott::GUI::Widgets {

namespace {

constexpr LiteralStyleClass ToggleMenuFlyoutItemStyleClass {
  "ToggleMenuFlyoutItem"};

const ImmutableStyle& ToggleMenuFlyoutItemWidgetStyle() {
  using namespace StaticTheme::Common;
  using namespace StaticTheme::Generic;
  using namespace StaticTheme::MenuFlyout;
  using namespace PseudoClasses;

  static const ImmutableStyle ret {
    StaticTheme::MenuFlyout::MenuFlyoutItemStyle()
    + Style().And(
      ToggleMenuFlyoutItemStyleClass,
      Style()
        .BackgroundColor(
          StaticTheme::MenuFlyout::ToggleMenuFlyoutItemRevealBackground)
        .BorderColor(
          StaticTheme::MenuFlyout::ToggleMenuFlyoutItemRevealBorderBrush)
        .BorderRadius(ControlCornerRadius)
        .BorderWidth(
          StaticTheme::MenuFlyout::ToggleMenuFlyoutItemRevealBorderThickness)
        .Color(StaticTheme::MenuFlyout::MenuFlyoutItemForeground)
        .Padding(StaticTheme::MenuFlyout::MenuFlyoutItemThemePadding)
        .Font(SystemFont::Resolve(ControlContentThemeFontSize))
        .And(
          Disabled,
          Style()
            .BackgroundColor(
              StaticTheme::MenuFlyout::
                ToggleMenuFlyoutItemRevealBackgroundDisabled)
            .BorderColor(
              StaticTheme::MenuFlyout::
                ToggleMenuFlyoutItemRevealBorderBrushDisabled)
            .Color(StaticTheme::MenuFlyout::MenuFlyoutItemForegroundDisabled))
        .And(
          Hover,
          Style()
            .BackgroundColor(
              StaticTheme::MenuFlyout::
                ToggleMenuFlyoutItemRevealBackgroundPointerOver)
            .BorderColor(
              StaticTheme::MenuFlyout::
                ToggleMenuFlyoutItemRevealBorderBrushPointerOver)
            .Color(
              StaticTheme::MenuFlyout::MenuFlyoutItemForegroundPointerOver))
        .And(
          Active,
          Style()
            .BackgroundColor(
              StaticTheme::MenuFlyout::
                ToggleMenuFlyoutItemRevealBackgroundPressed)
            .BorderColor(
              StaticTheme::MenuFlyout::
                ToggleMenuFlyoutItemRevealBorderBrushPressed)
            .Color(StaticTheme::MenuFlyout::MenuFlyoutItemForegroundPressed)))};
  return ret;
}

}// namespace

ToggleMenuFlyoutItem::ToggleMenuFlyoutItem(Window* const window)
  : MenuFlyoutItem(
      window,
      ToggleMenuFlyoutItemWidgetStyle(),
      StyleClasses {ToggleMenuFlyoutItemStyleClass}) {
  this->SetGlyph("\ue73e");
}

}// namespace FredEmmott::GUI::Widgets