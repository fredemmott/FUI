// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/Result.hpp>
#include <FredEmmott/GUI/StaticTheme/Button.hpp>
#include <FredEmmott/GUI/Widgets/Button.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/CaptionResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/ToolTipResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>

namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

struct ButtonResultMixin : CaptionResultMixin {
  template <class Self>
  decltype(auto) Accent(this Self&& self) {
    widget_from_result(self)->AddStyleClass(
      StaticTheme::Button::AccentButtonStyleClass);
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) DefaultAction(this Self&& self) {
    tWindow->SetDefaultAction([w = widget_from_result(self)] {
      if (!w->IsDisabled()) {
        w->Invoke();
      }
    });
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) CancelAction(this Self&& self) {
    tWindow->SetCancelAction([w = widget_from_result(self)] {
      if (!w->IsDisabled()) {
        w->Invoke();
      }
    });
    return std::forward<Self>(self);
  }
};

}// namespace FredEmmott::GUI_detail::immediate_detail

namespace FredEmmott::GUI::Immediate {

inline void EndButton() {
  GUI_detail::immediate_detail::EndWidget<Widgets::Button>();
}

template <void (*TEndWidget)() = nullptr, class TValue = void, class... TMixins>
using ButtonResult = Result<
  TEndWidget,
  TValue,
  GUI_detail::immediate_detail::ButtonResultMixin,
  GUI_detail::immediate_detail::ToolTipResultMixin,
  TMixins...>;

/** Start a button containing a child widget; for multiple widgets, use
 * a layout.
 *
 * Usage:
 *
 *   BeginButton(&clicked);
 *   ...
 *   EndButton();
 *
 * Or:
 *
 *   {
 *     const auto button = BeginButton(&clicked).Scoped();
 *     ...
 *   }
 *
 * @see `Button(...)` if you just want text
 */
ButtonResult<&EndButton> BeginButton(
  bool* clicked,
  ID id = ID {std::source_location::current()});

/// Create a button with a text label
[[nodiscard]]
ButtonResult<nullptr, bool> Button(
  std::string_view label,
  ID id = ID {std::source_location::current()});

/// Create a button with a text label
template <class... Args>
  requires(sizeof...(Args) >= 1)
[[nodiscard]] ButtonResult<nullptr, bool> Button(
  std::format_string<Args...> format,
  Args&&... args) {
  const auto [id, text] = ::FredEmmott::GUI_detail::immediate_detail::ParsedID(
    format, std::forward<Args>(args)...);
  return Button(text, id);
}

}// namespace FredEmmott::GUI::Immediate
