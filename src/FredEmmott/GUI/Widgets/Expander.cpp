// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "Expander.hpp"

#include <FredEmmott/GUI/StaticTheme.hpp>
#include <FredEmmott/GUI/StaticTheme/Common.hpp>
#include <FredEmmott/GUI/StaticTheme/Expander.hpp>
#include <FredEmmott/GUI/SystemFont.hpp>
#include <chrono>
#include <optional>

#include "Focusable.hpp"
#include "FredEmmott/GUI/SystemSettings.hpp"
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
constexpr LiteralStyleClass ExpanderContentHiddenStyleClass {
  "Expander/Content/Hidden"};
constexpr LiteralStyleClass ExpanderContentInnerStyleClass {
  "Expander/ContentInner"};
constexpr LiteralStyleClass ExpanderContentExpandedStyleClass {
  "Expander/ContentExpanded"};

constexpr auto ChevronRotationAnimation = CubicBezierStyleTransition(
  StaticTheme::Common::ControlFastAnimationDuration,
  StaticTheme::Common::ControlFastOutSlowInKeySpline);

constexpr auto ExpanderCornerRadius = StaticTheme::Common::ControlCornerRadius;

// Animations taken from Expander.xaml in WinUI3 v1.4.3; not in the
// themeresource
constexpr auto ContentExpandAnimation = CubicBezierStyleTransition(
  std::chrono::milliseconds(333),
  0.0f,
  0.0f,
  0.0f,
  1.0f);
constexpr auto ContentCollapseAnimation = CubicBezierStyleTransition(
  std::chrono::milliseconds(167),
  1.0f,
  1.0f,
  0.0f,
  1.0f);

const ImmutableStyle& ExpanderStyle() {
  static const ImmutableStyle ret {
    Style()
      .FlexDirection(FlexDirection::Column)
      .MinWidth(96.f)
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
      .BorderRadius(ExpanderCornerRadius)
      .BorderBottomLeftRadius(ExpanderCornerRadius, ContentCollapseAnimation)
      .BorderBottomRightRadius(ExpanderCornerRadius, ContentCollapseAnimation)
      .Color(ExpanderHeaderForeground)
      .MinHeight(ExpanderMinHeight)
      .Padding(ExpanderHeaderPadding)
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
        Disabled,
        Style()
          .BorderColor(ExpanderHeaderDisabledBorderBrush)
          .Color(ExpanderHeaderDisabledForeground))
      .And(
        ExpanderHeaderExpandedStyleClass,
        Style()
          .BorderBottomLeftRadius(0.0f, ContentExpandAnimation)
          .BorderBottomRightRadius(0.0f, ContentExpandAnimation)),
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
          .Color(ExpanderChevronPressedForeground))
      .And(
        Disabled,
        Style()
          .BackgroundColor(ExpanderChevronBackground)
          .BorderColor(ExpanderHeaderDisabledBorderBrush)
          .Color(ExpanderHeaderDisabledForeground)),
  };
  return ret;
}

const ImmutableStyle& ExpanderContentStyle() {
  static const ImmutableStyle ret {
    Style()
      .FlexDirection(FlexDirection::Column)
      .AlignSelf(Align::Stretch)
      .Display(Display::Flex)
      .Overflow(Overflow::Hidden)
      .And(ExpanderContentHiddenStyleClass, Style().Display(Display::None)),
  };
  return ret;
}

const ImmutableStyle& ExpanderContentInnerStyle() {
  static const ImmutableStyle ret {
    Style()
      .FlexDirection(FlexDirection::Column)
      .AlignSelf(Align::Stretch)
      .FlexShrink(0.0f)
      .MinHeight(ExpanderMinHeight)
      .PointerEvents(PointerEvents::None)
      .TranslateY(Length::Percent(-100.0f), ContentCollapseAnimation)
      .BackgroundColor(ExpanderContentBackground)
      .BorderColor(ExpanderContentBorderBrush)
      .BorderWidth(ExpanderContentDownBorderThickness)
      .BorderBottomLeftRadius(ExpanderCornerRadius)
      .BorderBottomRightRadius(ExpanderCornerRadius)
      .Padding(ExpanderContentPadding)
      .And(
        ExpanderContentExpandedStyleClass,
        Style()
          .PointerEvents(PointerEvents::Auto)
          .TranslateY(Length::Percent(0.0f), ContentExpandAnimation)),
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
    : Widget(
        window,
        ExpanderContentStyleClass,
        ExpanderContentStyle(),
        {ExpanderContentHiddenStyleClass}),
      mContentInner(new Widget(
        window,
        ExpanderContentInnerStyleClass,
        ExpanderContentInnerStyle())) {
    SetStructuralChildren({mContentInner});
    SetStructuralParentForLogicalChildren(mContentInner);
  }

  void SetExpanded(const bool expanded) {
    if (std::exchange(mExpanded, expanded) == expanded) {
      return;
    }

    mContentInner->ToggleStyleClass(
      ExpanderContentExpandedStyleClass, expanded);

    if (expanded) {
      this->RemoveStyleClass(ExpanderContentHiddenStyleClass);
      mHideAt = {};
    } else if ((!mFirstFrame) && SystemSettings::Get().GetAnimationsEnabled()) {
      mHideAt = std::chrono::steady_clock::now()
        + ContentCollapseAnimation.mDelay + ContentCollapseAnimation.mDuration;
    } else {
      this->AddStyleClass(ExpanderContentHiddenStyleClass);
    }
  }

  FrameRateRequirement GetFrameRateRequirement() const noexcept override {
    auto ret = Widget::GetFrameRateRequirement();
    if (mHideAt != decltype(mHideAt) {}) {
      ret += FrameRateRequirement::After {mHideAt};
    }
    if (mForceAnimation) {
      ret += FrameRateRequirement::SmoothAnimation {};
    }
    return ret;
  }

  void Tick(const std::chrono::steady_clock::time_point& now) override {
    mFirstFrame = false;
    mForceAnimation = false;

    if (mHideAt != decltype(mHideAt) {} && now >= mHideAt) {
      mHideAt = {};
      mForceAnimation = true;
      this->AddStyleClass(ExpanderContentHiddenStyleClass);
    }
    Widget::Tick(now);
  }

 private:
  bool mFirstFrame {true};
  bool mForceAnimation {false};
  bool mExpanded {false};
  Widget* mContentInner {};
  std::chrono::steady_clock::time_point mHideAt {};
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
