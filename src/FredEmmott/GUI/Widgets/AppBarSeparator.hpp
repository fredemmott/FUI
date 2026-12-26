// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "Widget.hpp"

namespace FredEmmott::GUI::Widgets {

class AppBarSeparator final : public Widget {
 public:
  explicit AppBarSeparator(Window*);
  ~AppBarSeparator() override;
};

}// namespace FredEmmott::GUI::Widgets
