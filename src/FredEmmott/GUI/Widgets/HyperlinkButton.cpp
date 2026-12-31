// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "HyperlinkButton.hpp"

#include <FredEmmott/GUI/StaticTheme/HyperlinkButton.hpp>

namespace FredEmmott::GUI::Widgets {
HyperlinkButton::HyperlinkButton(
  Window* const window,
  const StyleClasses& classes)
  : ButtonBase(
      window,
      LiteralStyleClass {"HyperlinkButton"},
      StaticTheme::HyperlinkButton::DefaultHyperlinkButtonStyle(),
      classes) {}

HyperlinkButton::~HyperlinkButton() = default;
}// namespace FredEmmott::GUI::Widgets
