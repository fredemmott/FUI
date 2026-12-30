// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/Result.hpp>
#include <FredEmmott/GUI/Widgets/ListView.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/widget_from_result.hpp>
#include <algorithm>
#include <concepts>
#include <functional>
#include <ranges>
#include <type_traits>
#include <utility>
#include <vector>

namespace FredEmmott::GUI::Immediate {

}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

template <class TKey>
struct ListViewContext : Widgets::Context {
  ~ListViewContext() override = default;

  std::vector<TKey> mKeys;
  std::vector<TKey>* mReorderResult {};
  bool mOrderNeedsApplying {};
  bool mItemsReordered {};
  bool mWasReordered {};
  bool mReadyToWriteOrder {};

  void BeginComposition() {
    mReorderResult = nullptr;
    mWasReordered = std::exchange(mItemsReordered, false);
    mReadyToWriteOrder = false;
  }

  void WriteOrder() {
    if (!mReadyToWriteOrder) {
      return;
    }
    if (mWasReordered && mReorderResult) {
      *mReorderResult = mKeys;
      mItemsReordered = false;
    }
    mReorderResult = nullptr;
  }
};

template <class T>
void MoveItem(std::vector<T>& items, const size_t from, const size_t to) {
  FUI_ASSERT(from < items.size() && to < items.size());
  if (from == to) {
    return;
  }
  if (from < to) {
    std::ranges::rotate(
      items.begin() + from, items.begin() + from + 1, items.begin() + to + 1);
  } else {
    std::ranges::rotate(
      items.begin() + to, items.begin() + from, items.begin() + from + 1);
  }
}

template <class TKey>
struct ListViewResultMixin {
  /**
   * Enables item reordering. When `order` is non-null, it receives the item
   * keys after a reorder, once the new order is available during composition.
   * The container must remain alive until the current ListView composition
   * ends. Scoped lists report widget IDs; range-based lists report the keys
   * returned by their `getID` function.
   */
  template <class Self>
  decltype(auto) Reorderable(
    this Self&& self,
    std::vector<TKey>* order = nullptr)
    requires std::copy_constructible<TKey>
  {
    const auto widget = widget_from_result<Widgets::ListView>(self);
    widget->SetItemsReorderable(true);
    auto context = widget->template GetOrCreateContext<ListViewContext<TKey>>();
    context->mReorderResult = order;
    context->WriteOrder();
    return std::forward<Self>(self);
  }

  [[nodiscard]] bool WasReordered(this const auto& self) {
    const auto widget = widget_from_result<const Widgets::ListView>(self);
    const auto context
      = widget->template GetContext<ListViewContext<TKey>>();
    return context && context->mWasReordered;
  }
};

}// namespace FredEmmott::GUI_detail::immediate_detail
namespace FredEmmott::GUI::Immediate {

template <class TKey>
using ListViewResultFor
  = Result<
    nullptr,
    void,
    GUI_detail::immediate_detail::ListViewResultMixin<TKey>>;

inline void EndListView() {
  auto* const list
    = GUI_detail::immediate_detail::GetCurrentParentNode<Widgets::ListView>();
  GUI_detail::immediate_detail::EndWidget<Widgets::ListView>();

  using TKey = Widgets::Widget::id_type;
  const auto context
    = list->GetOrCreateContext<
      GUI_detail::immediate_detail::ListViewContext<TKey>>();
  const bool restoreReorderability
    = context->mWasReordered && !list->AreItemsReorderable();
  if (restoreReorderability) {
    list->SetItemsReorderable(true);
  }
  context->mKeys.clear();
  list->ApplyItemReordering();
  if (restoreReorderability) {
    list->SetItemsReorderable(false);
  }
  for (const auto* const child: list->GetLogicalChildren()) {
    context->mKeys.push_back(child->GetID());
  }
  context->mReadyToWriteOrder = true;
  context->WriteOrder();
}

using BeginListViewResult = Result<
  &EndListView,
  void,
  GUI_detail::immediate_detail::ListViewResultMixin<Widgets::Widget::id_type>>;

inline BeginListViewResult BeginListView(
  const ID id = ID {std::source_location::current()}) {
  auto* const list
    = GUI_detail::immediate_detail::BeginWidget<Widgets::ListView>(id);
  list->SetItemsReorderable(false);
  using TKey = Widgets::Widget::id_type;
  const auto context
    = list->GetOrCreateContext<
      GUI_detail::immediate_detail::ListViewContext<TKey>>();
  context->BeginComposition();
  context->mKeys.clear();
  list->SetMoveCallback([list](const size_t from, const size_t to) {
    const auto context
      = list->GetContext<GUI_detail::immediate_detail::ListViewContext<TKey>>();
    FUI_ASSERT(context);
    GUI_detail::immediate_detail::MoveItem(context->mKeys, from, to);
    context->mItemsReordered = true;
    context->mWasReordered = true;
    context->mReadyToWriteOrder = false;
  });
  return {list};
}

inline void EndListViewItem() {
  GUI_detail::immediate_detail::EndWidget<Widgets::ListViewItem>();
}

using ListViewItemResult = Result<&EndListViewItem>;

inline ListViewItemResult BeginListViewItem(
  const ID id = ID {std::source_location::current()}) {
  auto* const list
    = GUI_detail::immediate_detail::GetCurrentParentNode<Widgets::ListView>();
  auto* const item
    = GUI_detail::immediate_detail::BeginWidget<Widgets::ListViewItem>(id);
  const auto context = list->GetOrCreateContext<
    GUI_detail::immediate_detail::ListViewContext<Widgets::Widget::id_type>>();
  context->mKeys.push_back(item->GetID());
  return {item};
}

/** Build a ListView from a mutable, reorderable range.
 *
 * Item keys must be stable, unique, and equality-comparable. A reorder updates
 * the stored key order during the drag event; the source range is rotated to
 * match that order the next time this function is called. If items are added
 * or removed before then, new items remain after the known items and retain
 * their relative order. `.Reorderable(&order)` writes the final key order to
 * `order` during that composition after the source range has been updated.
 * The output pointer is used only during the current composition and may be
 * null.
 */
template <
  std::ranges::random_access_range TItems,
  class TGetID,
  class TRenderItem>
  requires std::ranges::sized_range<TItems>
  && std::permutable<std::ranges::iterator_t<TItems>>
  && std::invocable<TGetID&, std::ranges::range_reference_t<TItems>>
  && std::invocable<TRenderItem&, std::ranges::range_reference_t<TItems>>
  && std::copy_constructible<std::remove_cvref_t<
    std::invoke_result_t<TGetID&, std::ranges::range_reference_t<TItems>>>>
  && std::equality_comparable<std::remove_cvref_t<
    std::invoke_result_t<TGetID&, std::ranges::range_reference_t<TItems>>>>
auto ListView(
  TItems& items,
  TGetID&& getID,
  TRenderItem&& renderItem,
  const ID id = ID {std::source_location::current()})
  -> ListViewResultFor<std::remove_cvref_t<
    std::invoke_result_t<TGetID&, std::ranges::range_reference_t<TItems>>>> {
  using namespace ::FredEmmott::GUI_detail::immediate_detail;
  using TKey = std::remove_cvref_t<
    std::invoke_result_t<TGetID&, std::ranges::range_reference_t<TItems>>>;

  auto* const list = BeginWidget<Widgets::ListView>(id);
  list->SetItemsReorderable(false);
  auto context = list->GetOrCreateContext<ListViewContext<TKey>>();
  context->BeginComposition();
  if (context->mOrderNeedsApplying) {
    auto current = std::ranges::begin(items);
    const auto last = std::ranges::end(items);
    for (const auto& desiredKey: context->mKeys) {
      const auto found = std::ranges::find_if(
        current, last, [&getID, &desiredKey](auto&& item) {
          return std::invoke(getID, item) == desiredKey;
        });
      if (found == last) {
        continue;
      }
      if (found != current) {
        std::ranges::rotate(current, found, found + 1);
      }
      ++current;
      if (current == last) {
        break;
      }
    }
    context->mOrderNeedsApplying = false;
  }
  context->mKeys.clear();
  list->SetMoveCallback([list](const size_t from, const size_t to) {
    const auto context = list->GetContext<ListViewContext<TKey>>();
    FUI_ASSERT(context);
    MoveItem(context->mKeys, from, to);
    context->mOrderNeedsApplying = true;
    context->mItemsReordered = true;
    context->mWasReordered = true;
    context->mReadyToWriteOrder = false;
  });

  for (auto&& item: items) {
    TKey key = std::invoke(getID, item);
    context->mKeys.push_back(key);
    const auto itemID = ID {key};
    BeginWidget<Widgets::ListViewItem>(itemID);
    std::invoke(renderItem, item);
    EndWidget<Widgets::ListViewItem>();
  }

  EndWidget<Widgets::ListView>();
  context->mReadyToWriteOrder = true;
  return ListViewResultFor<TKey> {list};
}

}// namespace FredEmmott::GUI::Immediate