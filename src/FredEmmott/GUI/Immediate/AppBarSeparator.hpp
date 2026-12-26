// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Widgets/AppBarSeparator.hpp>
#include <FredEmmott/GUI/detail/immediate/Widget.hpp>

#include "ID.hpp"

namespace FredEmmott::GUI::Immediate {

void AppBarSeparator(ID = ID {std::source_location::current()});

}// namespace FredEmmott::GUI::Immediate
