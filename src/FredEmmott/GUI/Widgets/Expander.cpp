// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "Expander.hpp"

#include <FredEmmott/GUI/StaticTheme/Common.hpp>
#include <FredEmmott/GUI/StaticTheme/Deprecated.hpp>
#include <FredEmmott/GUI/StaticTheme.hpp>
#include <FredEmmott/GUI/SystemFont.hpp>

#include "Focusable.hpp"
#include "Label.hpp"
#include "FredEmmott/GUI/Window.hpp"

namespace FredEmmott::GUI::Widgets {
namespace {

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
constexpr LiteralStyleClass ExpanderContentStyleClass {"Expander/Content"};
constexpr LiteralStyleClass ExpanderContentExpandedStyleClass {
  "Expander/ContentExpanded"};

const ImmutableStyle& ExpanderStyle() {
  using namespace StaticTheme::Deprecated;
  static const ImmutableStyle ret {
    Style()
      .FlexDirection(FlexDirection::Column)
      .Gap(2.0f)
      .Color(ExpanderForeground),
  };
  return ret;
}

const ImmutableStyle& ExpanderHeaderStyle() {
  using namespace StaticTheme::Deprecated;
  static const ImmutableStyle ret {
    Style()
      .FlexDirection(FlexDirection::Row)
      .AlignItems(Align::Center)
      .AlignSelf(Align::Stretch)
      .BackgroundColor(ExpanderBackground)
      .BorderRadius(StaticTheme::Common::OverlayCornerRadius)
      .MinHeight(ExpanderMinHeight)
      .Padding(ExpanderHeaderPadding)
      .PaddingTop(4)
      .PaddingBottom(4)
      .PaddingRight(8)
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
  using namespace StaticTheme::Deprecated;
  using namespace PseudoClasses;
  static const ImmutableStyle ret {
    Style()
      .AlignItems(Align::Center)
      .JustifyContent(Justify::Center)
      .Width(32)
      .Height(32)
      .BorderRadius(StaticTheme::Common::ControlCornerRadius)
      .BorderColor(ExpanderBorderBrush)
      .BorderWidth(0)
      .Font(SystemFont::ResolveGlyphFont(SystemFont::Usage::Body))
      .Color(ExpanderForeground)
      .And(
        Hover,
        Style()
          .BackgroundColor(ExpanderDropDownBackground)
          .BorderColor(ExpanderBorderPointerOverBrush)
          .BorderWidth(StyleProperty<float> {ExpanderBorderThickness}))
      .And(
        Active,
        Style()
          .BackgroundColor(ExpanderDropDownBackground)
          .BorderColor(ExpanderBorderPressedBrush)
          .BorderWidth(StyleProperty<float> {ExpanderBorderThickness})),
  };
  return ret;
}

const ImmutableStyle& ExpanderContentStyle() {
  using namespace StaticTheme::Deprecated;
  static const ImmutableStyle ret {
    Style()
      .FlexDirection(FlexDirection::Column)
      .AlignSelf(Align::Stretch)
      .Display(Display::None)
      .BackgroundColor(ExpanderBackground)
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
    + Style().And(
      ExpanderChevronGlyphStyleClass,
      Style()
        .Font(SystemFont::ResolveGlyphFont(SystemFont::Usage::Body))
        .PointerEvents(PointerEvents::None)),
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
    mChevron(new Widget(
      window,
      ExpanderChevronStyleClass,
      ExpanderChevronStyle())),
    mChevronGlyph(new Label(
      window,
      ExpanderChevronGlyphLabelStyleClass,
      ExpanderChevronGlyphStyle(),
      {ExpanderChevronGlyphStyleClass})),
    mContentRoot(new ExpanderContentRoot(window)) {
  mChevronGlyph->SetText(StaticTheme::Deprecated::ExpanderChevronGlyph);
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
  mChevronGlyph->SetText(
    expanded ? "\ue70e" : StaticTheme::Deprecated::ExpanderChevronGlyph);
}

void Expander::Toggle() {
  SetIsExpanded(!mIsExpanded);
}

}// namespace FredEmmott::GUI::Widgets
