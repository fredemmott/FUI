// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

namespace FredEmmott::GUI::StaticTheme {

enum class Theme {
  Light,
  Dark,
  HighContrast,
};

Theme GetCurrent();

}

namespace FredEmmott::GUI_detail::static_theme_detail {
using namespace FredEmmott::GUI::StaticTheme;
void PushOverride(std::optional<Theme>);
void PopOverride();
}// namespace FredEmmott::GUI_detail::static_theme_detail

namespace FredEmmott::GUI::StaticTheme {
using namespace ::FredEmmott::GUI_detail;
}// namespace FredEmmott::GUI::StaticTheme