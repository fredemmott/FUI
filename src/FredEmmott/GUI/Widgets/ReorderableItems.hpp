// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Widgets/ReorderableItem.hpp>
#include <algorithm>
#include <functional>
#include <ranges>
#include <unordered_map>
#include <vector>

namespace FredEmmott::GUI_detail::widget_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Widgets;

template <class TOnReorder>
bool ReorderItems(
  Widget* const container,
  std::vector<Widget*> children,
  ReorderableItem* const dragged,
  const float pointerY,
  const float pointerOffsetY,
  TOnReorder&& onReorder) {
  const auto draggedIt = std::ranges::find(children, dragged);
  if (draggedIt == children.end() || children.size() < 2) {
    return false;
  }

  const auto from = static_cast<size_t>(draggedIt - children.begin());
  const auto insertion = static_cast<size_t>(std::ranges::count_if(
    children, [dragged, pointerY](const Widget* const child) {
      if (child == dragged) {
        return false;
      }
      const auto top = child->GetTopLeftCanvasPoint().mY;
      return pointerY > top + child->GetSize().mHeight / 2.0f;
    }));
  const auto to = std::min(insertion, children.size() - 1);
  if (from == to) {
    const auto translateY
      = dragged->GetComputedStyle()
          .TranslateY()
          .and_then([dragged](const Length& l) {
            return dragged->ResolveHeight(l);
          })
          .value_or(0.f);
    const auto baseY = dragged->GetTopLeftCanvasPoint().mY - translateY;
    dragged->SetDragOffset(pointerY - pointerOffsetY - baseY);
    return false;
  }

  std::unordered_map<Widget*, float> oldPositions;
  oldPositions.reserve(children.size());
  for (auto* const child: children) {
    oldPositions.emplace(child, child->GetTopLeftCanvasPoint(container).mY);
  }
  const auto first = children.front();
  const auto firstTranslateY
    = first->GetComputedStyle()
        .TranslateY()
        .and_then([first](const Length& l) { return first->ResolveHeight(l); })
        .value_or(0.f);
  const auto firstBaseY = oldPositions.at(first) - firstTranslateY;
  auto gap = 0.0f;
  if (children.size() > 1) {
    const auto second = children[1];
    const auto secondTranslateY
      = second->GetComputedStyle()
          .TranslateY()
          .and_then([second](const Length& l) {
            return second->ResolveHeight(l);
          })
          .value_or(0.f);
    const auto secondBaseY = oldPositions.at(second) - secondTranslateY;
    gap = secondBaseY - firstBaseY - first->GetSize().mHeight;
  }

  if (from < to) {
    std::ranges::rotate(
      children.begin() + from,
      children.begin() + from + 1,
      children.begin() + to + 1);
  } else {
    std::ranges::rotate(
      children.begin() + to,
      children.begin() + from,
      children.begin() + from + 1);
  }
  std::invoke(onReorder, from, to, children);
  container->SetLogicalChildren(children);

  const auto containerTopY = container->GetTopLeftCanvasPoint().mY;
  auto nextY = firstBaseY;
  for (auto* const child: children) {
    if (child == dragged) {
      dragged->SetDragOffset(pointerY - pointerOffsetY - containerTopY - nextY);
    } else {
      static_cast<ReorderableItem*>(child)->AnimateShift(
        oldPositions.at(child) - nextY);
    }
    nextY += child->GetSize().mHeight + gap;
  }

  return true;
}

inline void ApplyItemOrder(
  Widget* const container,
  std::vector<Widget::id_type>& order) {
  if (order.empty()) {
    return;
  }

  auto children = container->GetStructuralChildren();
  std::unordered_map<Widget::id_type, size_t> ranks;
  ranks.reserve(order.size());
  for (size_t index = 0; index < order.size(); ++index) {
    ranks.try_emplace(order[index], index);
  }
  // Unknown IDs share the final rank; stable_sort preserves their relative
  // order.
  const auto unknownRank = order.size();
  const auto rank = [&ranks, unknownRank](const Widget* const item) {
    const auto it = ranks.find(item->GetID());
    return it == ranks.end() ? unknownRank : it->second;
  };
  std::ranges::stable_sort(
    children, [&rank](const Widget* const lhs, const Widget* const rhs) {
      return rank(lhs) < rank(rhs);
    });
  container->SetLogicalChildren(children);

  order.clear();
  order.reserve(children.size());
  for (const auto* const child: children) {
    order.push_back(child->GetID());
  }
}

}// namespace FredEmmott::GUI_detail::widget_detail
