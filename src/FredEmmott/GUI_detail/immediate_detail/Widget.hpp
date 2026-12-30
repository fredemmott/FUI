// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/ID.hpp>
#include <FredEmmott/GUI/Widgets/Widget.hpp>
#include <FredEmmott/GUI_detail/immediate_detail.hpp>
#include <ranges>

namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

static_assert(std::same_as<ID::value_type, Widgets::Widget::id_type>);

template <std::derived_from<Widgets::Widget> T, class... Args>
T* ChildlessWidget(const ID id, Args&&... args) {
  auto& frame = tStack.back();
  const auto hasID = [value = id.GetValue()](const Widget* const widget) {
    return widget->GetIDIfSet() == value;
  };

  if constexpr (Config::Debug) {
    if (std::ranges::any_of(frame.mNewSiblings, hasID)) {
      throw std::logic_error("All siblings must have different IDs");
    }
  }

  const auto pending = std::ranges::find_if(frame.mPending, hasID);

  if (pending == frame.mPending.end()) {
    const auto w = new T {
      tWindow,
      std::forward<Args>(args)...,
    };
    w->SetImmediateContext(GetCurrentParentNode(), id.GetValue());
    frame.mNewSiblings.push_back(w);
  } else {
    frame.mNewSiblings.push_back(*pending);
    frame.mPending.erase(pending);
  }

  return static_cast<T*>(frame.mNewSiblings.back());
}

template <std::derived_from<Widgets::Widget> T, class... Args>
T* BeginWidget(const ID id, Args&&... args) {
  const auto it = ChildlessWidget<T>(id, std::forward<Args>(args)...);
  FUI_ASSERT(it == GetCurrentNode<T>());

  tStack.emplace_back(
    it->GetLogicalChildren() | std::ranges::to<std::vector>());
  tStack.back().mNewSiblings.reserve(tStack.back().mPending.size());
  return it;
}

template <class T, class ApplyLogicalChildren>
void EndWidget(ApplyLogicalChildren&& applyLogicalChildren) {
  const auto parent = GetCurrentParentNode<T>();
  FUI_ASSERT(
    parent,
    "in EndWidget without a parent, or with a parent of a differing type");

  applyLogicalChildren(parent, tStack.back().mNewSiblings);
  tStack.pop_back();
}

template <class T = Widgets::Widget>
void EndWidget() {
  EndWidget<T>([](auto* const parent, const auto& children) {
    parent->SetLogicalChildren(children);
  });
}

void PushParentOverride(Widgets::Widget*);
void PopParentOverride();

}// namespace FredEmmott::GUI_detail::immediate_detail