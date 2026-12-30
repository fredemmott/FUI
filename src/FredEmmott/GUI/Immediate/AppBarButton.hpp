// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/Result.hpp>
#include <FredEmmott/GUI/Immediate/MenuFlyout.hpp>
#include <FredEmmott/GUI/Widgets/AppBarButton.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/ToolTipResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>

#include "ID.hpp"

namespace FredEmmott::GUI::Immediate {

using AppBarButtonResult = Result<
  nullptr,
  bool,
  GUI_detail::immediate_detail::ToolTipResultMixin>;

[[nodiscard]]
inline AppBarButtonResult AppBarButton(
  const std::string_view glyph,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  const auto w = GUI_detail::immediate_detail::ChildlessWidget<Widgets::AppBarButton>(id);
  w->SetGlyph(glyph);
  w->SetLabel(label);
  return {w, w->ConsumeWasActivated()};
}

[[nodiscard]]
MenuFlyoutResult BeginAppBarFlyoutButton(
  std::string_view glyph,
  std::string_view label,
  ID = ID {std::source_location::current()});

}// namespace FredEmmott::GUI::Immediate