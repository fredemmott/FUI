// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// Copyright (c) Microsoft Corporation. All rights reserved.
// SPDX-License-Identifier: MIT
#include "AppBarButton.hpp"

#include "FredEmmott/GUI/StaticTheme/AppBarButton.hpp"
#include "FredEmmott/GUI/StaticTheme/AppBarToggleButton.hpp"
#include "FredEmmott/GUI/StaticTheme/CommandBar.hpp"
#include "Label.hpp"

namespace FredEmmott::GUI::Widgets {

namespace {
constexpr LiteralStyleClass AppBarButtonStyleClass {"AppBarButton"};
constexpr LiteralStyleClass AppBarButtonOutlineStyleClass {
  "AppBarButton/Outline"};
constexpr LiteralStyleClass AppBarButtonLabelRightStyleClass {
  "AppBarButton/LabelRight"};
constexpr LiteralStyleClass AppBarButtonLabelHiddenStyleClass {
  "AppBarButton/LabelHidden"};
constexpr LiteralStyleClass AppBarButtonLabelCollapsedStyleClass {
  "AppBarButton/LabelCollapsed"};
constexpr LiteralStyleClass AppBarButtonLabelBottomClosedStyleClass {
  "AppBarButton/LabelBottomClosed"};
constexpr LiteralStyleClass AppBarButtonHasFlyoutStyleClass {
  "AppBarButton/HasFlyout"};
constexpr LiteralStyleClass AppBarButtonFlyoutOpenStyleClass {
  "AppBarButton/FlyoutOpen"};
constexpr LiteralStyleClass AppBarButtonToggleStyleClass {
  "AppBarButton/Toggle"};

constexpr LiteralStyleClass AppBarButtonBorderContainerStyleClass {
  "AppBarButton/Border"};
constexpr LiteralStyleClass AppBarButtonContentContainerStyleClass {
  "AppBarButton/Content"};
constexpr LiteralStyleClass AppBarButtonGlyphStyleClass {"AppBarButton/Glyph"};
constexpr LiteralStyleClass AppBarButtonLabelStyleClass {"AppBarButton/Label"};

const auto& AppBarButtonStyle() {
  using namespace PseudoClasses;
  using namespace StaticTheme::AppBarButton;
  static const ImmutableStyle ret {
    Style()
      .AlignItems(Align::Stretch)
      .AlignSelf(Align::FlexStart)
      .FlexDirection(FlexDirection::Column)
      .FlexGrow(0)
      .And(
        !*AppBarButtonLabelRightStyleClass,
        // Hardcoded in the XAML source
        Style().Width(68))
      .And(
        AppBarButtonFlyoutOpenStyleClass,
        Style().Descendants(
          AppBarButtonBorderContainerStyleClass,
          Style()
            .BackgroundColor(AppBarButtonBackgroundSubMenuOpened)
            .BorderColor(AppBarButtonBorderBrushSubMenuOpened)
            .Color(AppBarButtonForegroundSubMenuOpened))),
  };
  return ret;
}

const auto& AppBarButtonGlyphStyle() {
  using StaticTheme::Generic::AppBarButtonContentHeight;
  static const ImmutableStyle ret {
    Style().Font(SystemFont::ResolveGlyphFont(AppBarButtonContentHeight))};
  return ret;
}

const auto& AppBarButtonLabelStyle() {
  using namespace StaticTheme::AppBarButton;
  using namespace StaticTheme::AppBarToggleButton;
  static const ImmutableStyle ret {
    Style()
      .Font(SystemFont::Resolve(12))
      .Margin(AppBarButtonTextLabelMargin)
      .And(
        AppBarButtonLabelCollapsedStyleClass,
        Style().Display(Display::None))
      .And(
        AppBarButtonLabelBottomClosedStyleClass,
        Style().Display(Display::None))
      .And(
        AppBarButtonToggleStyleClass,
        Style().Margin(AppBarToggleButtonTextLabelMargin))};
  return ret;
}

const auto& AppBarToggleButtonBorderStyle() {
  using namespace PseudoClasses;
  using namespace StaticTheme::AppBarToggleButton;

  static const ImmutableStyle ret {
    Style()
      .BackgroundColor(AppBarToggleButtonBackground)
      .BorderColor(AppBarToggleButtonBorderBrush)
      .BorderWidth(AppBarToggleButtonBorderThemeThickness)
      .Color(AppBarToggleButtonForeground)
      .And(
        Hover,
        Style()
          .BackgroundColor(AppBarToggleButtonBackgroundPointerOver)
          .BorderColor(AppBarToggleButtonBorderBrushPointerOver)
          .Color(AppBarToggleButtonForegroundPointerOver))
      .And(
        Active,
        Style()
          .BackgroundColor(AppBarToggleButtonBackgroundPressed)
          .BorderColor(AppBarToggleButtonBorderBrushPressed)
          .Color(AppBarToggleButtonForegroundPressed))
      .And(
        Disabled,
        Style()
          .BackgroundColor(AppBarToggleButtonBackgroundDisabled)
          .BorderColor(AppBarToggleButtonBorderBrushDisabled)
          .Color(AppBarToggleButtonForegroundDisabled))
      .And(
        Checked,
        Style()
          .BackgroundColor(AppBarToggleButtonBackgroundChecked)
          .BorderColor(AppBarToggleButtonBorderBrushChecked)
          .Color(AppBarToggleButtonForegroundChecked)
          .And(
            Hover,
            Style()
              .BackgroundColor(AppBarToggleButtonBackgroundCheckedPointerOver)
              .BorderColor(AppBarToggleButtonBorderBrushCheckedPointerOver)
              .Color(AppBarToggleButtonForegroundCheckedPointerOver))
          .And(
            Active,
            Style()
              .BackgroundColor(AppBarToggleButtonBackgroundCheckedPressed)
              .BorderColor(AppBarToggleButtonBorderBrushCheckedPressed)
              .Color(AppBarToggleButtonForegroundCheckedPressed))
          .And(
            Disabled,
            Style()
              .BackgroundColor(AppBarToggleButtonBackgroundCheckedDisabled)
              .BorderColor(AppBarToggleButtonBorderBrushCheckedDisabled)
              .Color(AppBarToggleButtonForegroundCheckedDisabled))),
  };
  return ret;
}

const auto& AppBarButtonBorderStyle() {
  using namespace PseudoClasses;
  using namespace StaticTheme::Common;
  using namespace StaticTheme::AppBarButton;

  static const ImmutableStyle ret {
    Style()
      .BackgroundColor(AppBarButtonBackground)
      .BorderColor(AppBarButtonBorderBrush)
      .Color(AppBarButtonForeground)
      .BorderRadius(ControlCornerRadius)
      .FlexDirection(FlexDirection::Column)
      .And(
        Checked,
        Style().And(
          !*AppBarButtonToggleStyleClass,
          Style()
            .BackgroundColor(AppBarButtonBackgroundSubMenuOpened)
            .BorderColor(AppBarButtonBorderBrushSubMenuOpened)
            .Color(AppBarButtonForegroundSubMenuOpened)))
      // TODO: overflow margin
      .Margin(AppBarButtonInnerBorderMargin)
      .And(
        Hover,
        Style()
          .BackgroundColor(AppBarButtonBackgroundPointerOver)
          .BorderColor(AppBarButtonBorderBrushPointerOver)
          .Color(AppBarButtonForegroundPointerOver))
      .And(
        Active,
        Style()
          .BackgroundColor(AppBarButtonBackgroundPressed)
          .BorderColor(AppBarButtonBorderBrushPressed)
          .Color(AppBarButtonForegroundPressed))
      .And(
        Disabled,
        Style()
          .BackgroundColor(AppBarButtonBackgroundDisabled)
          .BorderColor(AppBarButtonBorderBrushDisabled)
          .Color(AppBarButtonForegroundDisabled))
      .And(
        AppBarButtonToggleStyleClass,
        AppBarToggleButtonBorderStyle()),
  };
  return ret;
}

const auto& AppBarButtonContentContainerStyle() {
  using namespace StaticTheme::AppBarButton;
  using namespace StaticTheme::AppBarToggleButton;
  using namespace StaticTheme::CommandBar;
  static const ImmutableStyle ret {
    Style()
      .AlignItems(Align::Center)
      .FlexDirection(FlexDirection::Column)
      .FlexGrow(0)
      .MinHeight(AppBarThemeMinHeight)
      // In the XAML, the content is not a child of the border - it's a z-order
      // overlap. We don't currently support that, so we have to use a child,
      // and undo the spacing.
      .Margin(-AppBarButtonInnerBorderMargin)
      .Descendants(
        AppBarButtonGlyphStyleClass,
        Style().Margin(AppBarButtonContentViewboxCollapsedMargin))
      .And(
        AppBarButtonLabelHiddenStyleClass,
        Style().MinHeight(AppBarThemeCompactHeight))
      .And(
        AppBarButtonLabelRightStyleClass,
        Style()
          .AlignItems(Align::FlexStart)
          .MinHeight(AppBarThemeCompactHeight)
          .FlexDirection(FlexDirection::Row)
          .JustifyContent(Justify::Center)
          .Descendants(
            AppBarButtonGlyphStyleClass,
            Style().Margin(AppBarButtonContentViewboxMargin))
          .Descendants(
            AppBarButtonLabelStyleClass,
            Style()
              .Margin(AppBarButtonTextLabelOnRightMargin)
              .And(
                AppBarButtonToggleStyleClass,
                Style().Margin(AppBarToggleButtonTextLabelOnRightMargin))))
  };
  return ret;
}

}// namespace

AppBarButton::AppBarButton(Window* const window)
  : Button(window, AppBarButtonStyleClass, AppBarButtonStyle()) {
  this->SetStructuralChildren({
    mBorderContainer = new Widget(
      window, AppBarButtonBorderContainerStyleClass, AppBarButtonBorderStyle()),
  });
  mBorderContainer->SetStructuralChildren({
    mContentContainer = new Widget(
      window,
      AppBarButtonContentContainerStyleClass,
      AppBarButtonContentContainerStyle()),
  });
  mContentContainer->SetStructuralChildren({
    mGlyph
    = new Label(window, AppBarButtonGlyphStyleClass, AppBarButtonGlyphStyle()),
    mLabel
    = new Label(window, AppBarButtonLabelStyleClass, AppBarButtonLabelStyle()),
  });
}

AppBarButton::~AppBarButton() = default;

void AppBarButton::SetIsToggleButton() {
  mBorderContainer->AddStyleClass(AppBarButtonToggleStyleClass);
  mLabel->AddStyleClass(AppBarButtonToggleStyleClass);
}

void AppBarButton::SetLabel(const std::string_view label) {
  mLabel->SetText(label);
}

void AppBarButton::SetGlyph(const std::string_view glyph) {
  mGlyph->SetText(glyph);
}

std::string_view AppBarButton::GetLabel() const noexcept {
  return mLabel->GetText();
}

std::string_view AppBarButton::GetGlyph() const noexcept {
  return mGlyph->GetText();
}

void AppBarButton::SetLabelPosition(
  const LabelPosition value, const bool commandBarOpen) {
  const bool labelVisible
    = value == LabelPosition::Right
    || (value == LabelPosition::Bottom && commandBarOpen);
  this->ToggleStyleClass(
    AppBarButtonLabelRightStyleClass, value == LabelPosition::Right);
  mContentContainer->ToggleStyleClass(
    AppBarButtonLabelRightStyleClass, value == LabelPosition::Right);
  mContentContainer->ToggleStyleClass(
    AppBarButtonLabelHiddenStyleClass, !labelVisible);
  mLabel->ToggleStyleClass(
    AppBarButtonLabelCollapsedStyleClass, value == LabelPosition::Collapsed);
  mLabel->ToggleStyleClass(
    AppBarButtonLabelBottomClosedStyleClass,
    value == LabelPosition::Bottom && !commandBarOpen);
}

void AppBarButton::SetIsOutline(const bool value) {
  if (mIsOutline == value) {
    return;
  }
  mIsOutline = value;
  this->ToggleStyleClass(AppBarButtonOutlineStyleClass, mIsOutline);
}

void AppBarButton::SetHasFlyout(const bool value) {
  mHasFlyout = value;
  this->ToggleStyleClass(AppBarButtonHasFlyoutStyleClass, value);
}

void AppBarButton::SetIsFlyoutOpen(const bool value) {
  this->ToggleStyleClass(AppBarButtonFlyoutOpenStyleClass, value);
}

}// namespace FredEmmott::GUI::Widgets