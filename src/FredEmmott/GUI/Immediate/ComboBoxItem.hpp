// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI_detail/immediate_detail/ToolTipResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail.hpp>

#include "ID.hpp"
#include "Result.hpp"

namespace FredEmmott::GUI::Immediate {

void EndComboBoxItem();

template <void (*TEndWidget)(), class TValue>
using ComboBoxItemResult
  = Result<TEndWidget, TValue, GUI_detail::immediate_detail::ToolTipResultMixin>;

ComboBoxItemResult<&EndComboBoxItem, void> BeginComboBoxItem(
  bool* selected,
  bool initiallySelected,
  ID id = ID {std::source_location::current()});

[[nodiscard]]
ComboBoxItemResult<nullptr, bool> ComboBoxItem(
  bool initiallySelected,
  std::string_view label,
  ID id = ID {std::source_location::current()});

template <class... Args>
[[nodiscard]]
ComboBoxItemResult<nullptr, bool> ComboBoxItem(
  bool initiallySelected,
  std::format_string<Args...> fmt,
  Args&&... args) {
  const auto [id, label]
    = ::FredEmmott::GUI_detail::immediate_detail::ParsedID {
      fmt, std::forward<Args>(args)...};
  return ComboBoxItem(initiallySelected, label, id);
}

}// namespace FredEmmott::GUI::Immediate