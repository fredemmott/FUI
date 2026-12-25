// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <format>
#include <string_view>

namespace FredEmmott::GUI::Immediate {

void WindowTitle(std::string_view);
/// Returns false if feature is unsupported or unavailable
[[nodiscard]]
bool WindowSubtitle(std::string_view);

template <class... Args>
  requires(sizeof...(Args) > 0)
void WindowTitle(std::format_string<Args...> fmt, Args&&... args) {
  WindowTitle(std::vformat(fmt.get(), std::make_format_args(args...)));
}

template <class... Args>
  requires(sizeof...(Args) > 0)
[[nodiscard]]
bool WindowSubtitle(std::format_string<Args...> fmt, Args&&... args) {
  return WindowSubtitle(
    std::vformat(fmt.get(), std::make_format_args(args...)));
}

}// namespace FredEmmott::GUI::Immediate