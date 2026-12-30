// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once
#include <FredEmmott/GUI/Immediate/selectable_key.hpp>
#include <FredEmmott/GUI/Widgets/Focusable.hpp>
#include <boost/container/flat_map.hpp>

namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

template <selectable_key_storage T>
class SelectionManager : public Widgets::Context {
 public:
  [[nodiscard]]
  bool HaveChangedKeys() const {
    FUI_ASSERT(mHaveFinalizedKeys);
    return mHaveChangedKeys;
  }

  [[nodiscard]]
  const auto& GetAllKeys() const {
    FUI_ASSERT(mHaveFinalizedKeys);
    return mAllKeys;
  }

  void FinalizeKeys() {
    if (mNextIndex < mAllKeys.size()) {
      mHaveChangedKeys = true;
      mAllKeys.resize(mNextIndex);
    }
    FUI_ASSERT(mNextIndex == mAllKeys.size());
    mHaveFinalizedKeys = true;
  }

  Widgets::ISelectionItem* BeginContainer(
    T* state,
    const bool selectFirstIfMissing = true) {
    mSelectedKey = *state;
    mNextIndex = 0;
    mHaveChangedKeys = false;
    mHaveFinalizedKeys = false;

    struct Item {
      std::size_t mIndex {};
      Widgets::ISelectionItem* mItem {};
      ItemContext* mContext {};
      T mKey {};
    };

    const auto items
      = mContainer->GetSelectionItems() | std::views::enumerate
      | std::views::transform([](const auto& pair) {
          const auto [idx, item] = pair;
          const auto ctx
            = item->GetWidget()->template GetContext<ItemContext>();
          FUI_ASSERT(
            ctx,
            "All managed ISelectionItems should be assigned an ItemContext on "
            "their first frame; is SelectionManager::BeginItem() called?");
          return Item {
            static_cast<std::size_t>(idx),
            item,
            ctx,
            ctx->mKey,
          };
        })
      | std::ranges::to<std::vector>();

    // 1. User interaction takes priority
    // 2. Then current selection by key
    // 3. Then min(size, last, index)

    std::optional<uint64_t> latestSelectionTime;
    Widgets::ISelectionItem* latestSelectedItem {};
    T latestSelectedKey {};
    for (auto& item: items) {
      const auto selectedAt = item.mItem->ConsumeWasSelected();
      item.mContext->mSelectedThisFrame = false;
      if (
        selectedAt
        && (!latestSelectionTime || *selectedAt >= *latestSelectionTime)) {
        latestSelectionTime = selectedAt;
        latestSelectedItem = item.mItem;
        latestSelectedKey = item.mKey;
      }
    }
    if (latestSelectedItem) {
      mSelectedKey = *state = latestSelectedKey;
      for (auto& item: items) {
        item.mContext->mSelectedThisFrame = item.mItem == latestSelectedItem;
      }
    }

    // Optimize "no new or removed items"
    if (
      mSelectedKey == *state && mSelectedIndex < items.size()
      && items.at(mSelectedIndex).mKey == *state) {
      return latestSelectedItem;
    }

    if (
      const auto it = std::ranges::find(items, *state, &Item::mKey);
      it != items.end()) {
      mSelectedKey = it->mKey;
      it->mItem->Select();
      std::ignore = it->mItem->ConsumeWasSelected();
      return latestSelectedItem;
    }

    if (items.empty()) {
      mSelectedIndex = 0;
      return latestSelectedItem;
    }

    if (!selectFirstIfMissing) {
      return latestSelectedItem;
    }

    mSelectedIndex
      = std::clamp<std::size_t>(mSelectedIndex, 0, items.size() - 1);
    auto& item = items.at(mSelectedIndex);
    mSelectedKey = *state = item.mKey;
    item.mItem->Select();
    item.mContext->mSelectedThisFrame
      = item.mItem->ConsumeWasSelected().has_value();
    return latestSelectedItem;
  }

  Widgets::ISelectionItem* BeginContainer(
    const bool selectFirstIfMissing) {
    return BeginContainer(&mSelectedKey, selectFirstIfMissing);
  }

  [[nodiscard]]
  static auto& Get(Widgets::ISelectionContainer* const container) {
    auto& self
      = *container->GetWidget()->GetOrCreateContext<SelectionManager>();
    self.mContainer = container;
    return self;
  }

  static void BeginContainer(
    Widgets::ISelectionContainer* const container,
    T* state) {
    std::ignore = Get(container).BeginContainer(state);
  }

  [[nodiscard]]
  static bool BeginItem(
    const T& key,
    Widgets::ISelectionItem* item,
    const bool synchronizeSelection = true) {
    auto& self = *item->GetSelectionContainer()
                    ->GetWidget()
                    ->GetContext<SelectionManager<T>>();
    const auto widget = item->GetWidget();
    const auto ctx = widget->GetOrCreateContext<ItemContext>();
    ctx->mKey = key;
    const auto idx = self.mNextIndex++;

    if (idx < self.mAllKeys.size()) {
      auto& keyAtIndex = self.mAllKeys[idx];
      if (keyAtIndex != key) {
        self.mHaveChangedKeys = true;
        keyAtIndex = key;
      }
    } else {
      FUI_ASSERT(idx == self.mAllKeys.size());
      self.mHaveChangedKeys = true;
      self.mAllKeys.push_back(key);
    }

    if (key != self.mSelectedKey || !synchronizeSelection) {
      return false;
    }
    self.mSelectedIndex = idx;
    item->Select();
    std::ignore = item->ConsumeWasSelected();
    return std::exchange(ctx->mSelectedThisFrame, false);
  }

  template <selectable_key U>
    requires std::same_as<T, selectable_key_storage_t<std::decay_t<U>>>
    && (!std::same_as<T, std::decay_t<U>>)
  [[nodiscard]]
  static bool BeginItem(
    U&& key,
    Widgets::ISelectionItem* item,
    const bool synchronizeSelection = true) {
    return BeginItem(
      selectable_key_traits<std::decay_t<U>>::to_key(key),
      item,
      synchronizeSelection);
  }

 private:
  struct ItemContext : Widgets::Context {
    ~ItemContext() override = default;
    T mKey {};
    bool mSelectedThisFrame {};
  };

  Widgets::ISelectionContainer* mContainer {};

  /// 0 can mean 'first item', but can also mean 'no items' or 'first frame'
  std::size_t mNextIndex {};

  std::size_t mSelectedIndex {};
  T mSelectedKey {};
  std::vector<T> mAllKeys;
  bool mHaveChangedKeys {false};
  bool mHaveFinalizedKeys {false};
};

}// namespace FredEmmott::GUI_detail::immediate_detail