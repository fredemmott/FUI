// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "AppBarSeparator.hpp"

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;

void AppBarSeparator(const ID id) {
  immediate_detail::ChildlessWidget<Widgets::AppBarSeparator>(id);
}

}// namespace FredEmmott::GUI::Immediate
