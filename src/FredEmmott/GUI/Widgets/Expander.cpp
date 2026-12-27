// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "Expander.hpp"

#include <FredEmmott/GUI/StaticTheme.hpp>
#include <FredEmmott/GUI/StaticTheme/Common.hpp>
#include <FredEmmott/GUI/StaticTheme/Expander.hpp>
#include <FredEmmott/GUI/SystemFont.hpp>

#include "Focusable.hpp"
#include "FredEmmott/GUI/Window.hpp"
#include "Label.hpp"

namespace FredEmmott::GUI::Widgets {
namespace {
using namespace StaticTheme::Expander;

constexpr LiteralStyleClass ExpanderStyleClass {"Expander"};
constexpr LiteralStyleClass ExpanderHeaderStyleClass {"Expander/Header"};
constexpr LiteralStyleClass ExpanderHeaderExpandedStyleClass {
  "Expander/HeaderExpanded"};
constexpr LiteralStyleClass ExpanderHeaderRootStyleClass {
  "Expander/HeaderContent"};
constexpr LiteralStyleClass ExpanderChevronStyleClass {"Expander/Chevron"};
constexpr LiteralStyleClass ExpanderChevronGlyphLabelStyleClass {"Label"};
constexpr LiteralStyleClass ExpanderChevronGlyphStyleClass {
  "Expander/ChevronGlyph"};
constexpr LiteralStyleClass ExpanderChevronExpandedStyleClass {
  "Expander/ChevronExpanded"};
constexpr LiteralStyleClass ExpanderContentStyleClass {"Expander/Content"};
constexpr LiteralStyleClass ExpanderContentExpandedStyleClass {
  "Expander/ContentExpanded"};

constexpr auto ChevronRotationAnimation = CubicBezierStyleTransition(
  StaticTheme::Common::ControlFastAnimationDuration,
  StaticTheme::Common::ControlFastOutSlowInKeySpline);

const ImmutableStyle& ExpanderStyle() {
  static const ImmutableStyle ret {
    Style()
      .FlexDirection(FlexDirection::Column)
      .Gap(2.0f)
      .Color(ExpanderHeaderForeground),
  };
  return ret;
}

const ImmutableStyle& ExpanderHeaderStyle() {
  using namespace PseudoClasses;
  static const ImmutableStyle ret {
    Style()
      .FlexDirection(FlexDirection::Row)
      .AlignItems(Align::Center)
      .AlignSelf(Align::Stretch)
      .BackgroundColor(ExpanderHeaderBackground)
      .BorderColor(ExpanderHeaderBorderBrush)
      .BorderWidth(StyleProperty<float> {ExpanderHeaderBorderThickness})
      .BorderRadius(StaticTheme::Common::OverlayCornerRadius)
      .Color(ExpanderHeaderForeground)
      .MinHeight(ExpanderMinHeight)
      .Padding(ExpanderHeaderPadding)
      .PaddingTop(4)
      .PaddingBottom(4)
      .And(
        Hover,
        Style()
          .BorderColor(ExpanderHeaderBorderPointerOverBrush)
          .Color(ExpanderHeaderForegroundPointerOver))
      .And(
        Active,
        Style()
          .BorderColor(ExpanderHeaderBorderPressedBrush)
          .Color(ExpanderHeaderForegroundPressed))
      .And(
        ExpanderHeaderExpandedStyleClass,
        Style().BorderBottomLeftRadius(0).BorderBottomRightRadius(0)),
  };
  return ret;
}

const ImmutableStyle& ExpanderHeaderRootStyle() {
  static const ImmutableStyle ret {
    Style()
      .FlexDirection(FlexDirection::Row)
      .AlignItems(Align::Center)
      .FlexGrow(1)
      .Gap(4),
  };
  return ret;
}

const ImmutableStyle& ExpanderChevronStyle() {
  using namespace PseudoClasses;
  static const ImmutableStyle ret {
    Style()
      .AlignItems(Align::Center)
      .JustifyContent(Justify::Center)
      .Width(ExpanderChevronButtonSize)
      .Height(ExpanderChevronButtonSize)
      .Margin(ExpanderChevronMargin)
      .BorderRadius(StaticTheme::Common::ControlCornerRadius)
      .BackgroundColor(ExpanderChevronBackground)
      .BorderColor(ExpanderChevronBorderBrush)
      .BorderWidth(StyleProperty<float> {ExpanderChevronBorderThickness})
      .Color(ExpanderChevronForeground)
      .And(
        Hover,
        Style()
          .BackgroundColor(ExpanderChevronPointerOverBackground)
          .BorderColor(ExpanderChevronBorderPointerOverBrush)
          .BorderWidth(StyleProperty<float> {ExpanderChevronBorderThickness})
          .Color(ExpanderChevronPointerOverForeground))
      .And(
        Active,
        Style()
          .BackgroundColor(ExpanderChevronPressedBackground)
          .BorderColor(ExpanderChevronBorderPressedBrush)
          .BorderWidth(StyleProperty<float> {ExpanderChevronBorderThickness})
          .Color(ExpanderChevronPressedForeground)),
  };
  return ret;
}

const ImmutableStyle& ExpanderContentStyle() {
  static const ImmutableStyle ret {
    Style()
      .FlexDirection(FlexDirection::Column)
      .AlignSelf(Align::Stretch)
      .Display(Display::None)
      .BackgroundColor(ExpanderContentBackground)
      .BorderColor(ExpanderContentBorderBrush)
      .BorderWidth(ExpanderContentDownBorderThickness)
      .BorderBottomLeftRadius(StaticTheme::Common::OverlayCornerRadius)
      .BorderBottomRightRadius(StaticTheme::Common::OverlayCornerRadius)
      .Padding(ExpanderContentPadding)
      .And(ExpanderContentExpandedStyleClass, Style().Display(Display::Flex)),
  };
  return ret;
}

const ImmutableStyle& ExpanderChevronGlyphStyle() {
  static const ImmutableStyle ret {
    StaticTheme::Generic::TextBlockClassStyles()
      + Style()
          .And(
            ExpanderChevronGlyphStyleClass,
            Style()
              .Font(
                SystemFont::ResolveGlyphFont(SystemFont::Usage::Body)
                  .WithSize(ExpanderChevronGlyphSize))
              .PointerEvents(PointerEvents::None)
              .TransformOriginX(0.5f)
              .TransformOriginY(0.5f)
              .Rotate(0.0f, ChevronRotationAnimation))
          .And(
            ExpanderChevronExpandedStyleClass,
            Style().Rotate(180.0f, ChevronRotationAnimation)),
  };
  return ret;
}

class ExpanderHeader final : public Widget, public IInvocable {
 public:
  ExpanderHeader(Window* window, Expander* expander)
    : Widget(
        window,
        ExpanderHeaderStyleClass,
        ExpanderHeaderStyle(),
        {PseudoClasses::ExplicitMouseButtonSink}),
      IInvocable(this),
      mExpander(expander) {}

  void Invoke() override {
    mExpander->Toggle();
    MarkActivated();
  }

  void SetExpanded(const bool expanded) {
    ToggleStyleClass(ExpanderHeaderExpandedStyleClass, expanded);
  }

  void SetHeaderRoot(Widget* root) {
    SetStructuralParentForLogicalChildren(root);
  }

 protected:
  EventHandlerResult OnClick(const MouseEvent& event) override {
    if (
      event.Get<MouseEvent::ButtonReleaseEvent>().mReleasedButtons
      == MouseButton::Left) {
      Invoke();
    }
    std::ignore = Widget::OnClick(event);
    return EventHandlerResult::StopPropagation;
  }

 private:
  Expander* const mExpander;
};

class ExpanderContentRoot final : public Widget {
 public:
  explicit ExpanderContentRoot(Window* window)
    : Widget(window, ExpanderContentStyleClass, ExpanderContentStyle()) {}

  void SetExpanded(const bool expanded) {
    ToggleStyleClass(ExpanderContentExpandedStyleClass, expanded);
  }
};

}// namespace

Expander::Expander(Window* const window)
  : Widget(window, ExpanderStyleClass, ExpanderStyle()),
    mHeader(new ExpanderHeader(window, this)),
    mHeaderRoot(new Widget(
      window,
      ExpanderHeaderRootStyleClass,
      ExpanderHeaderRootStyle())),
    mChevron(
      new Widget(window, ExpanderChevronStyleClass, ExpanderChevronStyle())),
    mChevronGlyph(new Label(
      window,
      ExpanderChevronGlyphLabelStyleClass,
      ExpanderChevronGlyphStyle(),
      {ExpanderChevronGlyphStyleClass})),
    mContentRoot(new ExpanderContentRoot(window)) {
  mChevronGlyph->SetText(ExpanderChevronDownGlyph);
  mChevron->SetStructuralChildren({mChevronGlyph});
  mHeader->SetStructuralChildren({mHeaderRoot, mChevron});
  static_cast<ExpanderHeader*>(mHeader)->SetHeaderRoot(mHeaderRoot);
  this->SetStructuralChildren({mHeader, mContentRoot});
  this->SetStructuralParentForLogicalChildren(mContentRoot);
}

Expander::~Expander() = default;

void Expander::SetIsExpanded(const bool expanded) {
  if (mIsExpanded == expanded) {
    return;
  }
  mIsExpanded = expanded;
  static_cast<ExpanderHeader*>(mHeader)->SetExpanded(expanded);
  static_cast<ExpanderContentRoot*>(mContentRoot)->SetExpanded(expanded);
  mChevronGlyph->ToggleStyleClass(ExpanderChevronExpandedStyleClass, expanded);
}

void Expander::Toggle() {
  SetIsExpanded(!mIsExpanded);
}

}// namespace FredEmmott::GUI::Widgets
