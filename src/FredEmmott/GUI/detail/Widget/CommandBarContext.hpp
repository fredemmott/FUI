// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/ID.hpp>
#include <FredEmmott/GUI/Widgets/Widget.hpp>

#include <unordered_map>
#include <unordered_set>

namespace FredEmmott::GUI::Widgets {

class CommandBar;

namespace detail {

struct CommandBarContext : Context {
  CommandBar* mWidget {nullptr};
  Immediate::ID mID {0};
  Widget* mSecondaryItemsRoot {nullptr};
  std::unordered_map<Immediate::ID::value_type, Widget*> mOverflowWidgets;
  std::unordered_set<Immediate::ID::value_type> mOverflowActivations;
  std::unordered_map<Immediate::ID::value_type, bool> mOverflowToggleStates;
  bool mOverflowOpen {false};
  bool mClosePopupRequested {false};
};

}// namespace detail
}// namespace FredEmmott::GUI::Widgets