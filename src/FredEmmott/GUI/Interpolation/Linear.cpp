// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "Linear.hpp"

#include "FredEmmott/GUI/Font.hpp"
#include "FredEmmott/GUI/StylePropertyTypes.hpp"

namespace FredEmmott::GUI::Interpolation {

Brush Linear(const Brush& startRef, const Brush& endRef, float ratio) {
  const auto start = startRef.GetSolidColor();
  const auto end = endRef.GetSolidColor();
  if (!(start && end)) {
    return ratio < 0.5 ? startRef : endRef;
  }
  return Linear(*start, *end, ratio);
}

Font Linear(const Font& startRef, const Font& endRef, float ratio) {
  const auto start = startRef.GetMetrics().mSize;
  const auto end = endRef.GetMetrics().mSize;
  if (std::abs(start - end) < std::numeric_limits<float>::epsilon() * start) {
    return endRef;
  }
  return endRef.WithSize(Linear(start, end, ratio));
}

CornerRadius Linear(
  const CornerRadius& startRef,
  const CornerRadius& endRef,
  const float ratio) {
  if (startRef.IsUniform() && endRef.IsUniform()) {
    return {
      Linear(startRef.GetUniformValue(), endRef.GetUniformValue(), ratio)};
  }
  return {
    Linear(startRef.GetTopLeft(), endRef.GetTopLeft(), ratio),
    Linear(startRef.GetTopRight(), endRef.GetTopRight(), ratio),
    Linear(startRef.GetBottomRight(), endRef.GetBottomRight(), ratio),
    Linear(startRef.GetBottomLeft(), endRef.GetBottomLeft(), ratio),
  };
}

Length Linear(
  const Length& startRef,
  const Length& endRef,
  const float ratio) noexcept {
  const auto au = startRef.GetUnit(), bu = endRef.GetUnit();
  ;
  if (au != bu) {
    return (ratio < 0.5f) ? startRef : endRef;
  }

  switch (au /* == bu */) {
    case Unit::Undefined:
    case Unit::Auto:
      return (ratio < 0.5f) ? startRef : endRef;
    case Unit::Percent:
      return Length::Percent(
        Linear(startRef.GetValue(), endRef.GetValue(), ratio));
    case Unit::DIP:
      return {Linear(startRef.GetValue(), endRef.GetValue(), ratio)};
  }
  std::unreachable();
}
// Not in header to allow forward declaration
static_assert(lerpable<Length>);

}// namespace FredEmmott::GUI::Interpolation