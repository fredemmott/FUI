// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI_detail/immediate_detail.hpp>
#include <format>
#include <string_view>

#include "ID.hpp"
#include "Result.hpp"

namespace FredEmmott::GUI::Immediate {

void EndMenuFlyout();
using MenuFlyoutResult = Result<
  &EndMenuFlyout,
  bool,
  immediate_detail::WidgetlessResultMixin,
  immediate_detail::ConditionallyScopeableResultMixin>;
using MenuFlyoutSubItemResult = Result<
  &EndMenuFlyout,
  bool,
  immediate_detail::WidgetlessResultMixin,
  immediate_detail::ConditionallyScopeableResultMixin,
  immediate_detail::InternalWidgetResultMixin>;

[[nodiscard]]
MenuFlyoutResult BeginMenuFlyout(ID = ID {std::source_location::current()});
[[nodiscard]]
MenuFlyoutResult BeginMenuFlyout(
  bool* open,
  ID = ID {std::source_location::current()});

[[nodiscard]]
MenuFlyoutSubItemResult BeginMenuFlyoutSubItem(
  std::string_view glyph,
  std::string_view label,
  ID = ID {std::source_location::current()});

[[nodiscard]]
inline MenuFlyoutSubItemResult BeginMenuFlyoutSubItem(
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  return BeginMenuFlyoutSubItem({}, label, id);
}

template <class... Args>
  requires(sizeof...(Args) > 0)
[[nodiscard]]
MenuFlyoutSubItemResult BeginMenuFlyoutSubItem(
  const std::string_view glyph,
  std::format_string<std::string_view> format,
  Args&&... args) {
  const auto [id, label]
    = immediate_detail::ParsedID(format, std::forward<Args>(args)...);
  return BeginMenuFlyoutSubItem(glyph, label, id);
}

inline void EndMenuFlyoutSubItem() {
  EndMenuFlyout();
}

using MenuFlyoutItemResult = Result<nullptr, bool>;
using ToggleMenuFlyoutItemResult = Result<nullptr, bool>;

[[nodiscard]]
ToggleMenuFlyoutItemResult ToggleMenuFlyoutItem(
  bool* isChecked,
  std::string_view label,
  ID = ID {std::source_location::current()});

[[nodiscard]]
MenuFlyoutItemResult MenuFlyoutItem(
  std::string_view glyph,
  std::string_view label,
  ID = ID {std::source_location::current()});

[[nodiscard]]
inline MenuFlyoutItemResult MenuFlyoutItem(
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  return MenuFlyoutItem({}, label, id);
}

template <class... Args>
  requires(sizeof...(Args) > 0)
[[nodiscard]]
MenuFlyoutItemResult MenuFlyoutItem(
  const std::string_view glyph,
  std::format_string<std::string_view> format,
  Args&&... args) {
  const auto [id, label]
    = immediate_detail::ParsedID(format, std::forward<Args>(args)...);
  return MenuFlyoutItem(glyph, label, id);
}

void MenuFlyoutSeparator(ID = ID {std::source_location::current()});

}// namespace FredEmmott::GUI::Immediate

namespace FredEmmott::GUI::Widgets {
class AppBarButton;
}

namespace FredEmmott::GUI::Immediate {
MenuFlyoutResult BeginAppBarButtonMenuFlyout(
  Widgets::AppBarButton*,
  bool* open,
  bool wasActivated,
  ID);
}