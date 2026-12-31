// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

namespace FredEmmott::GUI {

enum class Unit {
  Undefined,
  DIP,
  Percent,
  Auto,
};

struct Length {
  Length() : Length(std::numeric_limits<float>::quiet_NaN(), Unit::Undefined) {}

  /* implicit */ constexpr Length(const float value) noexcept
    : Length(value, Unit::DIP) {}

  static constexpr Length Percent(const float value) noexcept {
    return {value, Unit::Percent};
  }

  static constexpr Length Auto() noexcept {
    return {std::numeric_limits<float>::quiet_NaN(), Unit::Auto};
  }

  [[nodiscard]]
  constexpr Unit GetUnit() const noexcept {
    return mUnit;
  }

  [[nodiscard]]
  constexpr float GetValue() const noexcept {
    return mValue;
  }

  constexpr bool operator==(const Length&) const noexcept = default;

 private:
  constexpr Length(const float value, const Unit unit) noexcept
    : mUnit(unit),
      mValue(value) {}
  Unit mUnit {Unit::DIP};
  float mValue {};
};

enum class FlexWrap {
  NoWrap,
  Wrap,
  WrapReverse,
};

enum class PointerEvents {
  Auto,
  None,
};

enum class TextAlign {
  Left,
  Center,
  Right,
};

enum class StylePropertyScope {
  Self,
  SelfAndChildren,
  SelfAndDescendants,
};

enum class StylePropertyPriority {
  UserAgentBaseline,
  Inherited,
  UserAgent,
  Normal,
  Important,
};

enum class Cursor {
  Default,
  Pointer,// Hand
  Text,// I-beam cursor
};

enum class Overflow {
  Visible,
  Hidden,
  Scroll,
};

enum class Display {
  Flex,
  None,
  Contents,
};

enum class FlexDirection {
  Column,
  ColumnReverse,
  Row,
  RowReverse,
};

enum class Align {
  Auto,
  FlexStart,
  Center,
  FlexEnd,
  Stretch,
  Baseline,
  SpaceBetween,
  SpaceAround,
  SpaceEvenly,
};

enum class BoxSizing {
  BorderBox,
  ContentBox,
};

enum class Justify {
  FlexStart,
  Center,
  FlexEnd,
  SpaceBetween,
  SpaceAround,
  SpaceEvenly
};

enum class PositionType {
  Static,
  Relative,
  Absolute,
};

}// namespace FredEmmott::GUI
