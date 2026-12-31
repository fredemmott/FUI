// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// Copyright (c) Microsoft Corporation. All rights reserved.
// SPDX-License-Identifier: MIT
#include "AppBarButton.hpp"

#include "FredEmmott/GUI/StaticTheme/AppBarButton.hpp"
#include "FredEmmott/GUI/StaticTheme/AppBarToggleButton.hpp"
#include "FredEmmott/GUI/StaticTheme/CommandBar.hpp"
#include "FredEmmott/GUI/Window.hpp"
#include "Label.hpp"

namespace FredEmmott::GUI::Widgets {

namespace {
constexpr LiteralStyleClass AppBarButtonStyleClass {"AppBarButton"};
constexpr LiteralStyleClass AppBarButtonOutlineStyleClass {
  "AppBarButton/Outline"};
constexpr LiteralStyleClass AppBarButtonLabelRightStyleClass {
  "AppBarButton/LabelRight"};
constexpr LiteralStyleClass AppBarButtonLabelCollapsedStyleClass {
  "AppBarButton/LabelCollapsed"};
constexpr LiteralStyleClass AppBarButtonLabelBottomStyleClass {
  "AppBarButton/LabelBottom"};
constexpr LiteralStyleClass AppBarButtonToggleStyleClass {
  "AppBarButton/Toggle"};
constexpr LiteralStyleClass AppBarButtonCommandBarOpenStyleClass {
  "AppBarButton/CommandBarOpen"};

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
      // Value hardcoded in the XAML source
      .MinWidth(68),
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
      .TextAlign(TextAlign::Center)
      .FlexShrink(1)
      .Margin(AppBarButtonTextLabelMargin)
      .And(AppBarButtonLabelCollapsedStyleClass, Style().Display(Display::None))
      .And(
        AppBarButtonLabelBottomStyleClass,
        Style()
          .Display(Display::None)
          .And(
            AppBarButtonCommandBarOpenStyleClass,
            Style().Display(Display::Flex)))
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
      .And(AppBarButtonToggleStyleClass, AppBarToggleButtonBorderStyle()),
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
      .MinHeight(AppBarThemeCompactHeight)
      .Descendants(
        AppBarButtonGlyphStyleClass,
        Style().Margin(AppBarButtonContentViewboxCollapsedMargin))
      .And(
        AppBarButtonLabelBottomStyleClass,
        Style().And(
          AppBarButtonCommandBarOpenStyleClass,
          Style().MinHeight(AppBarThemeMinHeight)))
      .And(
        AppBarButtonLabelRightStyleClass,
        Style()
          .AlignItems(Align::FlexStart)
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
                Style().Margin(AppBarToggleButtonTextLabelOnRightMargin))))};
  return ret;
}

}// namespace

AppBarButton::AppBarButton(Window* const window)
  : ButtonBase(window, AppBarButtonStyleClass, AppBarButtonStyle()) {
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
    mLabel = new Label(window),
  });
  mLabel->AddStyleClass(AppBarButtonLabelStyleClass);
  mLabel->SetMutableStyles(AppBarButtonLabelStyle());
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

Widget::EventHandlerResult AppBarButton::OnClick(const MouseEvent& event) {
  if (
    event.Get<MouseEvent::ButtonReleaseEvent>().mReleasedButtons
    == MouseButtons::Left) {
    Invoke();
    return EventHandlerResult::StopPropagation;
  }
  return Widget::OnClick(event);
}

void AppBarButton::SetLabelPosition(const CommandBarLabelPosition value) {
  this->ToggleStyleClass(
    AppBarButtonLabelRightStyleClass, value == CommandBarLabelPosition::Right);
  mContentContainer->ToggleStyleClass(
    AppBarButtonLabelRightStyleClass, value == CommandBarLabelPosition::Right);
  mContentContainer->ToggleStyleClass(
    AppBarButtonLabelBottomStyleClass,
    value == CommandBarLabelPosition::Bottom);
  mLabel->ToggleStyleClass(
    AppBarButtonLabelCollapsedStyleClass,
    value == CommandBarLabelPosition::Collapsed);
  mLabel->ToggleStyleClass(
    AppBarButtonLabelBottomStyleClass,
    value == CommandBarLabelPosition::Bottom);
}

void AppBarButton::SetIsOutline(const bool value) {
  if (mIsOutline == value) {
    return;
  }
  mIsOutline = value;
  this->ToggleStyleClass(AppBarButtonOutlineStyleClass, mIsOutline);
}

void AppBarButton::SetCommandBarIsOpen(const bool value) {
  mLabel->ToggleStyleClass(AppBarButtonCommandBarOpenStyleClass, value);
  mContentContainer->ToggleStyleClass(
    AppBarButtonCommandBarOpenStyleClass, value);
}

}// namespace FredEmmott::GUI::Widgets