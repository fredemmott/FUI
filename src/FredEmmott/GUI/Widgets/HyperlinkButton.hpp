// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "ButtonBase.hpp"

namespace FredEmmott::GUI::Widgets {

class HyperlinkButton final : public ButtonBase {
 public:
  explicit HyperlinkButton(Window*, const StyleClasses& classes = {});
  ~HyperlinkButton() override;
};

}// namespace FredEmmott::GUI::Widgets