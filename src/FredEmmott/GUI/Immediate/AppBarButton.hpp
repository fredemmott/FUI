// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/Result.hpp>
#include <FredEmmott/GUI/Widgets/AppBarButton.hpp>
#include <FredEmmott/GUI/Widgets/CommandBar.hpp>
#include <FredEmmott/GUI/detail/immediate/ToolTipResultMixin.hpp>
#include <FredEmmott/GUI/detail/immediate/Widget.hpp>

#include "ID.hpp"

namespace FredEmmott::GUI::Immediate {

namespace immediate_detail {

struct AppBarButtonResultMixin {
  template <class Self>
  decltype(auto) Compact(this Self&& self, const bool compact = true) {
    const auto w = immediate_detail::GetCurrentNode<Widgets::AppBarButton>();
    w->SetIsCompact(compact);
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) Flyout(this Self&& self, bool* open) {
    const auto w = immediate_detail::GetCurrentNode<Widgets::AppBarButton>();
    if (open && self.GetValue()) {
      *open = true;
    }
    w->SetHasFlyout(open != nullptr);
    w->SetIsFlyoutOpen(open && *open);
    return std::forward<Self>(self);
  }
};

}// namespace immediate_detail

using AppBarButtonResult = Result<
  nullptr,
  bool,
  immediate_detail::ToolTipResultMixin,
  immediate_detail::AppBarButtonResultMixin>;

[[nodiscard]]
inline AppBarButtonResult AppBarButton(
  const std::string_view glyph,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  const auto w = immediate_detail::ChildlessWidget<Widgets::AppBarButton>(id);
  w->SetGlyph(glyph);
  w->SetLabel(label);
  auto* const parentNode = immediate_detail::GetCurrentParentNode();
  auto* commandBar = dynamic_cast<Widgets::CommandBar*>(parentNode);
  if (!commandBar && parentNode) {
    commandBar = dynamic_cast<Widgets::CommandBar*>(
      parentNode->GetStructuralParentOrNull());
  }
  if (commandBar) {
    commandBar->InvokeAppBarButtonIfOverflowActivated(w);
  }
  return {w, w->ConsumeWasActivated()};
}

}// namespace FredEmmott::GUI::Immediate