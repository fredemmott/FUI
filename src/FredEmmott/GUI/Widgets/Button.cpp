// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "Button.hpp"

#include <FredEmmott/GUI/StaticTheme.hpp>
#include <FredEmmott/GUI/StaticTheme/Button.hpp>

using namespace FredEmmott::utility;
using namespace FredEmmott::GUI::StaticTheme;

namespace FredEmmott::GUI::Widgets {

namespace {
constexpr LiteralStyleClass ButtonStyleClass("Button");
auto& ButtonStyles() {
  static const auto ret = Button::MakeImmutableStyle({});
  return ret;
}
}// namespace

Button::Button(Window* const window)
  : ButtonBase(
      window,
      ButtonStyleClass,
      ButtonStyles()) {}

Button::~Button() = default;

ImmutableStyle Button::MakeImmutableStyle(const Style& mixin) {
  return ImmutableStyle {
    StaticTheme::Button::DefaultButtonStyle()
      + Style()
          .AlignSelf(Align::FlexStart)
          .Descendants({}, Style().PointerEvents(PointerEvents::None))
      + mixin,
  };
}

}// namespace FredEmmott::GUI::Widgets
