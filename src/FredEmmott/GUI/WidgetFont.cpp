// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "WidgetFont.hpp"

#include "Font.hpp"
#include "SystemFont.hpp"
#include "FredEmmott/GUI_detail/font_detail.hpp"

namespace FredEmmott::GUI::WidgetFont {
namespace font_detail = ::FredEmmott::GUI_detail::font_detail;

using namespace font_detail;

Font Resolve(const Usage usage) noexcept {
  switch (usage) {
    case ControlContent:
      return SystemFont::Body;
  }
  std::unreachable();
}

}// namespace FredEmmott::GUI::WidgetFont