// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/ID.hpp>
#include <FredEmmott/GUI/Widgets/Widget.hpp>
#include <FredEmmott/GUI_detail/widget_detail.hpp>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace FredEmmott::GUI::Widgets {
class CommandBar;
}

namespace FredEmmott::GUI_detail::widget_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Widgets;

struct CommandBarContext : Context {
  using OverflowActivation = std::optional<NativePoint>;

  struct OverflowWidget {
    Widget* mWidget {nullptr};
    Immediate::ID::value_type mCommandID {};
  };

  CommandBar* mWidget {nullptr};
  Immediate::ID mID {0};
  Widget* mSecondaryItemsRoot {nullptr};
  std::unordered_map<Immediate::ID::value_type, OverflowWidget>
    mOverflowWidgets;
  std::unordered_map<Immediate::ID::value_type, OverflowActivation>
    mOverflowActivations;
  std::unordered_map<Immediate::ID::value_type, bool> mOverflowToggleStates;
  bool mOverflowOpen {false};
  std::shared_ptr<widget_detail::PopupCloseRequestState> mPopupCloseRequests {
    std::make_shared<widget_detail::PopupCloseRequestState>()};
};

inline Immediate::ID::value_type GetCommandBarCommandID(
  const Widget* widget, const Widget* commandBar) {
  std::string path;
  while (widget && widget != commandBar) {
    path.append(std::to_string(widget->GetID()));
    path.push_back('/');
    widget = widget->GetLogicalParentOrNull();
  }
  return Immediate::ID {std::string_view {path}}.GetValue();
}

}// namespace FredEmmott::GUI_detail::widget_detail