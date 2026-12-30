// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Widgets/SwapChainPanel.hpp>

#include "FredEmmott/GUI_detail/immediate_detail/CaptionResultMixin.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/ToolTipResultMixin.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"
#include "Result.hpp"

namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

struct SwapChainPanelResultMixin {
  template <class Self>
  decltype(auto) OnFrame(
    this Self&& self,
    Widgets::SwapChainPanel::FrameCallback callback) {
    widget_from_result<Widgets::SwapChainPanel>(self)->SetFrameCallback(
      std::move(callback));
    return std::forward<Self>(self);
  }
  [[nodiscard]]
  auto GetSwapChain(this auto&& self) {
    return widget_from_result<Widgets::SwapChainPanel>(self)->GetSwapChain();
  }

  template <class Self>
  decltype(auto) GetSwapChain(this Self&& self, SwapChain* p) {
    FUI_ASSERT(p);
    *p = widget_from_result<Widgets::SwapChainPanel>(self)->GetSwapChain();
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) GetSwapChain(
    this Self&& self,
    std::invocable<SwapChain> auto&& fn) {
    std::invoke(
      std::forward<decltype(fn)>(fn),
      widget_from_result<Widgets::SwapChainPanel>(self)->GetSwapChain());
    return std::forward<Self>(self);
  }
};

}// namespace FredEmmott::GUI_detail::immediate_detail

namespace FredEmmott::GUI::Immediate {

using SwapChainPanelResult = Result<
  nullptr,
  void,
  GUI_detail::immediate_detail::SwapChainPanelResultMixin,
  GUI_detail::immediate_detail::CaptionResultMixin,
  GUI_detail::immediate_detail::ToolTipResultMixin>;

[[nodiscard]]
inline SwapChainPanelResult SwapChainPanel(
  const ID id = ID {std::source_location::current()}) {
  return GUI_detail::immediate_detail::ChildlessWidget<Widgets::SwapChainPanel>(id);
}

template <class T>
  requires requires(SwapChainPanelResult r, std::remove_cvref_t<T> v) {
    std::ignore = r.GetSwapChain(v);
  }
inline SwapChainPanelResult SwapChainPanel(
  T&& swapChainReceiver,
  const ID id = ID {std::source_location::current()}) {
  return SwapChainPanel(id).GetSwapChain(std::forward<T>(swapChainReceiver));
}

}// namespace FredEmmott::GUI::Immediate
