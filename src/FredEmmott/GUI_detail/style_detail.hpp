// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/StaticTheme/Theme.hpp>
#include <FredEmmott/GUI/StylePropertyTypes.hpp>
#include <FredEmmott/GUI/WindowBackdrop.hpp>
#include <type_traits>

namespace FredEmmott::GUI {
template <class T>
class StyleProperty;
}

#define FUI_ENUM_STYLE_PROPERTY_TYPES(X) \
  X(GUI::Align, Align) \
  X(GUI::BoxSizing, BoxSizing) \
  X(GUI::Brush, Brush) \
  X(GUI::Cursor, Cursor) \
  X(GUI::Display, Display) \
  X(GUI::FlexDirection, FlexDirection) \
  X(GUI::Font, Font) \
  X(GUI::Justify, Justify) \
  X(GUI::Length, Length) \
  X(GUI::Overflow, Overflow) \
  X(GUI::PointerEvents, PointerEvents) \
  X(GUI::PositionType, PositionType) \
  X(GUI::StaticTheme::Theme, Theme) \
  X(GUI::TextAlign, TextAlign) \
  X(GUI::WindowBackdrop, WindowBackdrop) \
  X(float, Float)

/** Properties of the form `mPrefixSuffix`, `mPrefixEdgeSuffix`
 *
 * `X` is called as `X(Y, Prefix, Suffix)`
 * `X` and `Y` are arbitrary user-supplied values/expressions/macros/...
 *
 * e.g. `mMarginLeft`, `mBorderLeftWidth`
 */
#define FUI_STYLE_EDGE_PROPERTIES(X, Y) \
  X(Y, Margin, ) \
  X(Y, Padding, ) \
  X(Y, Border, Width) \
  X(Y, Outline, Offset)

#define FUI_IMPL_EXPAND_EDGES(X, PREFIX, SUFFIX) \
  X(PREFIX##Left##SUFFIX, float, Self) \
  X(PREFIX##Top##SUFFIX, float, Self) \
  X(PREFIX##Right##SUFFIX, float, Self) \
  X(PREFIX##Bottom##SUFFIX, float, Self)

#define FUI_STYLE_CORNER_PROPERTIES(X, Y) \
  X(Y, Border, Radius) \
  X(Y, Outline, Radius)

#define FUI_IMPL_EXPAND_CORNERS(X, PREFIX, SUFFIX) \
  X(PREFIX##TopLeft##SUFFIX, float, Self) \
  X(PREFIX##TopRight##SUFFIX, float, Self) \
  X(PREFIX##BottomRight##SUFFIX, float, Self) \
  X(PREFIX##BottomLeft##SUFFIX, float, Self)

#define FUI_ENUM_STYLE_PROPERTIES(X) \
  X(AlignContent, GUI::Align, Self) \
  X(AlignItems, GUI::Align, Self) \
  X(AlignSelf, GUI::Align, Self) \
  X(AspectRatio, float, Self) \
  X(BackgroundColor, Brush, Self) \
  X(BorderColor, Brush, Self) \
  X(BoxSizing, GUI::BoxSizing, Self) \
  X(Bottom, float, Self) \
  X(Color, Brush, SelfAndDescendants) \
  X(Cursor, GUI::Cursor, SelfAndDescendants) \
  X(Display, GUI::Display, Self) \
  X(FlexBasis, float, Self) \
  X(FlexDirection, GUI::FlexDirection, Self) \
  X(FlexGrow, float, Self) \
  X(FlexShrink, float, Self) \
  X(Font, GUI::Font, SelfAndDescendants) \
  X(Gap, float, Self) \
  X(Height, float, Self) \
  X(JustifyContent, GUI::Justify, Self) \
  X(Left, float, Self) \
  X(MaxHeight, float, Self) \
  X(MaxWidth, float, Self) \
  X(MinHeight, float, Self) \
  X(MinWidth, float, Self) \
  X(Opacity, float, Self) \
  X(OutlineColor, Brush, Self) \
  X(OutlineWidth, float, Self) \
  X(Overflow, GUI::Overflow, Self) \
  X(PointerEvents, GUI::PointerEvents, Self) \
  X(Position, GUI::PositionType, Self) \
  X(Right, float, Self) \
  X(Rotate, float, Self) \
  X(ScaleX, float, Self) \
  X(ScaleY, float, Self) \
  X(TextAlign, GUI::TextAlign, SelfAndDescendants) \
  X(Top, float, Self) \
  X(TransformOriginX, float, Self) \
  X(TransformOriginY, float, Self) \
  X(TranslateX, Length, Self) \
  X(TranslateY, Length, Self) \
  X(Width, float, Self) \
  X(WindowBackdrop, GUI::WindowBackdrop, Self) \
  X(WindowTheme, GUI::StaticTheme::Theme, Self) \
  FUI_STYLE_EDGE_PROPERTIES(FUI_IMPL_EXPAND_EDGES, X) \
  FUI_STYLE_CORNER_PROPERTIES(FUI_IMPL_EXPAND_CORNERS, X)

namespace FredEmmott::GUI_detail::style_detail {
using namespace FredEmmott::GUI;

// This will show up in compiler error messages, giving a clearer hint at the
// problem
template <class T>
struct this_style_property_type_must_be_specialized_by_style_property_key {};

template <class T>
struct default_value_by_type_t {
  static constexpr auto value = std::nullopt;
};

template <>
struct default_value_by_type_t<float> {
  static constexpr float value {std::numeric_limits<float>::quiet_NaN()};
};

template <class T>
  requires std::is_scoped_enum_v<T>
struct default_value_by_type_t<T> {
  static constexpr T value {};
};

template <>
struct default_value_by_type_t<FlexDirection> {
  static constexpr auto value {FlexDirection::Row};
};

template <>
struct default_value_by_type_t<PositionType> {
  static constexpr auto value {PositionType::Relative};
};

template <>
struct default_value_by_type_t<Align> {
  static constexpr auto value
    = this_style_property_type_must_be_specialized_by_style_property_key<
      Align> {};
};

enum class StylePropertyKey {
#define FUI_DECLARE_STYLE_PROPERTY(NAME, ...) NAME,
  FUI_ENUM_STYLE_PROPERTIES(FUI_DECLARE_STYLE_PROPERTY)
#undef FUI_DECLARE_STYLE_PROPERTY
};

template <StylePropertyKey K>
struct property_type_t;
template <StylePropertyKey K>
struct default_property_scope_t;
#define FUI_DECLARE_STYLE_PROPERTY_SPECIALIZATIONS(NAME, TYPE, SCOPE) \
  template <> \
  struct property_type_t<StylePropertyKey::NAME> : std::type_identity<TYPE> { \
  }; \
  template <> \
  struct default_property_scope_t<StylePropertyKey::NAME> \
    : std::integral_constant<StylePropertyScope, StylePropertyScope::SCOPE> { \
  };
FUI_ENUM_STYLE_PROPERTIES(FUI_DECLARE_STYLE_PROPERTY_SPECIALIZATIONS)
#undef FUI_DECLARE_STYLE_PROPERTY_SPECIALIZATIONS

template <StylePropertyKey K>
struct default_property_value_t {
  using type = property_type_t<K>::type;
  static constexpr auto value = default_value_by_type_t<type>::value;
};

template <>
struct default_property_value_t<StylePropertyKey::AlignContent> {
  static constexpr auto value = Align::Stretch;
};

template <>
struct default_property_value_t<StylePropertyKey::AlignItems> {
  static constexpr auto value = Align::Stretch;
};

template <>
struct default_property_value_t<StylePropertyKey::AlignSelf> {
  static constexpr auto value = Align::Auto;
};

template <StylePropertyKey K>
constexpr auto default_property_value_v = default_property_value_t<K>::value;
template <StylePropertyKey K>
constexpr auto default_property_scope_v = default_property_scope_t<K>::value;

constexpr StylePropertyScope GetDefaultPropertyScope(
  const StylePropertyKey prop) {
  switch (prop) {
#define FUI_DECLARE_PROPERTY_CASE(NAME, TYPE, SCOPE) \
  case StylePropertyKey::NAME: \
    return StylePropertyScope::SCOPE;
    FUI_ENUM_STYLE_PROPERTIES(FUI_DECLARE_PROPERTY_CASE)
#undef FUI_DECLARE_PROPERTY_CASE
  }
  std::unreachable();
}

template <class... Value>
void VisitStyleProperty(
  const StylePropertyKey key,
  auto&& visitor,
  Value&&... value) {
  switch (key) {
#define PROPERTY_CASE(NAME, TYPE, SCOPE) \
  case StylePropertyKey::NAME: \
    std::invoke( \
      visitor, get<StyleProperty<TYPE>>(std::forward<Value>(value))...); \
    return;
    FUI_ENUM_STYLE_PROPERTIES(PROPERTY_CASE)
#undef PROPERTY_CASE
  }
  throw std::logic_error("Invalid property key");
}

}// namespace FredEmmott::GUI_detail::style_detail

namespace FredEmmott::GUI {
using namespace ::FredEmmott::GUI_detail;
}
