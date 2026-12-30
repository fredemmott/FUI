// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/Result.hpp>
#include <FredEmmott/GUI/Widgets/CommandBar.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>

#include "ID.hpp"

namespace FredEmmott::GUI::Immediate {

using LabelPosition = Widgets::CommandBarLabelPosition;

}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

struct CommandBarResultMixin {
  template <class Self>
  decltype(auto) LabelPosition(
    this Self&& self, const Widgets::CommandBarLabelPosition labelPosition) {
    const auto w
      = GUI_detail::immediate_detail::GetCurrentParentNode<Widgets::CommandBar>();
    w->SetLabelPosition(labelPosition);
    return std::forward<Self>(self);
  }
};

}// namespace FredEmmott::GUI_detail::immediate_detail
namespace FredEmmott::GUI::Immediate {

void EndCommandBar();
using CommandBarResult
  = Result<
    &EndCommandBar,
    void,
    GUI_detail::immediate_detail::CommandBarResultMixin>;

void EndCommandBarSecondaryItems();
using CommandBarSecondaryItemsResult = Result<
  &EndCommandBarSecondaryItems,
  bool,
  GUI_detail::immediate_detail::WidgetlessResultMixin,
  GUI_detail::immediate_detail::ConditionallyScopeableResultMixin>;

[[nodiscard]]
CommandBarResult BeginCommandBar(ID = ID {std::source_location::current()});

[[nodiscard]]
CommandBarSecondaryItemsResult BeginCommandBarSecondaryItems();

}// namespace FredEmmott::GUI::Immediate
