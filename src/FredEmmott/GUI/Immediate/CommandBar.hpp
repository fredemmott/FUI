// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/Result.hpp>
#include <FredEmmott/GUI/Widgets/CommandBar.hpp>
#include <FredEmmott/GUI/detail/immediate/Widget.hpp>

#include "ID.hpp"

namespace FredEmmott::GUI::Immediate {

namespace immediate_detail {

struct CommandBarResultMixin {
  template <class Self>
  decltype(auto) Compact(this Self&& self, const bool compact = true) {
    const auto w
      = immediate_detail::GetCurrentParentNode<Widgets::CommandBar>();
    w->SetIsCompact(compact);
    return std::forward<Self>(self);
  }
};

}// namespace immediate_detail

void EndCommandBar();
using CommandBarResult
  = Result<&EndCommandBar, void, immediate_detail::CommandBarResultMixin>;

void EndCommandBarSecondaryItems();
using CommandBarSecondaryItemsResult = Result<
  &EndCommandBarSecondaryItems,
  void,
  immediate_detail::WidgetlessResultMixin>;

[[nodiscard]]
CommandBarResult BeginCommandBar(ID = ID {std::source_location::current()});

[[nodiscard]]
CommandBarSecondaryItemsResult BeginCommandBarSecondaryItems();

}// namespace FredEmmott::GUI::Immediate
