// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/ID.hpp>
#include <FredEmmott/GUI/Widgets/Widget.hpp>
#include <FredEmmott/GUI/detail/widget_detail.hpp>
#include <memory>
#include <optional>
#include <unordered_map>

namespace FredEmmott::GUI::Widgets {

class CommandBar;

namespace detail {

struct CommandBarContext : Context {
  using OverflowActivation = std::optional<NativePoint>;

  CommandBar* mWidget {nullptr};
  Immediate::ID mID {0};
  Widget* mSecondaryItemsRoot {nullptr};
  std::unordered_map<Immediate::ID::value_type, Widget*> mOverflowWidgets;
  std::unordered_map<Immediate::ID::value_type, OverflowActivation>
    mOverflowActivations;
  std::unordered_map<Immediate::ID::value_type, bool> mOverflowToggleStates;
  bool mOverflowOpen {false};
  std::shared_ptr<widget_detail::PopupCloseRequestState> mPopupCloseRequests {
    std::make_shared<widget_detail::PopupCloseRequestState>()};
};

}// namespace detail
}// namespace FredEmmott::GUI::Widgets