// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "ResizeToFit.hpp"

#include <FredEmmott/GUI_detail/immediate_detail.hpp>

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;

void ResizeToFit() {
  immediate_detail::tResizeNextFrame = true;
  immediate_detail::tNeedAdditionalFrame = true;
}

}// namespace FredEmmott::GUI::Immediate
