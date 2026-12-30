// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/ID.hpp>
#include <FredEmmott/GUI/Widgets/Widget.hpp>
#include <FredEmmott/GUI/Window.hpp>
#include <format>

#include "widget_detail.hpp"

namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

using Widget = Widgets::Widget;

// The current container is `mNewSiblings.back()` on the top-except-one entry
struct StackEntry final {
  std::vector<Widget*> mPending;
  std::vector<Widget*> mNewSiblings;
};

extern thread_local std::vector<StackEntry> tStack;
extern thread_local Window* tWindow;
extern thread_local bool tNeedAdditionalFrame;
extern thread_local bool tResizeThisFrame;
extern thread_local bool tResizeNextFrame;

template <std::derived_from<Widget> T = Widget>
T* GetCurrentNode() {
  if (tStack.back().mNewSiblings.empty()) {
    return nullptr;
  }
  return ::FredEmmott::GUI_detail::widget_detail::widget_cast<T>(
    tStack.back().mNewSiblings.back());
}

template <std::derived_from<Widget> T = Widget>
T* GetCurrentParentNode() {
  if (tStack.size() < 2) {
    return nullptr;
  }
  const auto& frame = tStack.at(tStack.size() - 2);
  return ::FredEmmott::GUI_detail::widget_detail::widget_cast<T>(
    frame.mNewSiblings.back());
}

struct ParsedID {
  ID mID {0};
  std::string mText;

  ParsedID() = delete;
  template <class... Args>
  explicit ParsedID(std::format_string<Args...> fmt, Args&&... args) {
    const auto formatted = std::format(fmt, std::forward<Args>(args)...);

    const auto fmtView = fmt.get();
    const auto i = fmtView.rfind("##");
    if (i == std::string_view::npos) {
      mID = ID {formatted};
      mText = formatted;
      return;
    }

    const auto j = formatted.rfind("##");
    mID = ID {formatted.substr(j + 2)};
    mText = formatted.substr(0, j);
  }
};

}// namespace FredEmmott::GUI_detail::immediate_detail