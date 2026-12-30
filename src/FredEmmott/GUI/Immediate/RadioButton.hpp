// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <concepts>
#include <type_traits>

#include "FredEmmott/GUI/Widgets/RadioButton.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/SelectionManager.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/ToolTipResultMixin.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"
#include "FredEmmott/GUI_detail/immediate_detail.hpp"
#include "ID.hpp"
#include "Result.hpp"
#include "selectable_key.hpp"

namespace FredEmmott::GUI::Immediate {

inline void EndRadioButton() {
  GUI_detail::immediate_detail::EndWidget<Widgets::RadioButton>();
}

template <void (*TEndWidget)(), class TValue>
using RadioButtonResult
  = Result<TEndWidget, TValue, GUI_detail::immediate_detail::ToolTipResultMixin>;

template <selectable_key T>
RadioButtonResult<&EndRadioButton, void> BeginRadioButton(
  bool* clicked,
  const T key,
  const ID id = ID {std::source_location::current()}) {
  FUI_ASSERT(clicked);
  using namespace ::FredEmmott::GUI_detail::immediate_detail;
  const auto widget = BeginWidget<Widgets::RadioButton>(id);
  using TS = selectable_key_storage_t<std::decay_t<T>>;
  *clicked = SelectionManager<TS>::BeginItem(key, widget);
  return widget;
}

template <selectable_key T>
RadioButtonResult<nullptr, bool> RadioButton(
  const T key,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  bool clicked {};
  const auto result = BeginRadioButton(&clicked, key, id);
  Label(label);
  EndRadioButton();
  return {result, clicked};
}

template <selectable_key T, class... Args>
  requires(sizeof...(Args) > 0)
RadioButtonResult<nullptr, bool>
RadioButton(const T key, std::format_string<Args...> format, Args&&... args) {
  const auto [id, text]
    = ::FredEmmott::GUI_detail::immediate_detail::ParsedID(
      format, std::forward<Args>(args)...);
  return RadioButton<T>(key, std::string_view {text}, id);
}

}// namespace FredEmmott::GUI::Immediate