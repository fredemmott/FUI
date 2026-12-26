// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/Result.hpp>
#include <FredEmmott/GUI/Widgets/CommandBar.hpp>
#include <FredEmmott/GUI/detail/immediate/Widget.hpp>

#include "ID.hpp"

namespace FredEmmott::GUI::Immediate {

void EndCommandBar();
using CommandBarResult = Result<&EndCommandBar>;

[[nodiscard]]
CommandBarResult BeginCommandBar(
  ID = ID {std::source_location::current()});

}// namespace FredEmmott::GUI::Immediate
