// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Widgets/ReorderableItem.hpp>
#include <functional>
#include <utility>
#include <vector>

namespace FredEmmott::GUI::Widgets {

class ListViewItem;

class ListView : public Widget {
 public:
  explicit ListView(Window*);
  ~ListView() override;

  void SetItemsReorderable(const bool value) noexcept {
    mItemsReorderable = value;
  }
  bool AreItemsReorderable() const noexcept { return mItemsReorderable; }

  void SetMoveCallback(std::function<void(size_t, size_t)> callback) {
    mMoveCallback = std::move(callback);
  }

  void ApplyItemReordering();
  bool Reorder(ListViewItem*, float pointerY, float pointerOffsetY);

 private:
  std::function<void(size_t, size_t)> mMoveCallback;
  std::vector<Widget::id_type> mItemsOrder;
  bool mItemsReorderable {};
};

class ListViewItem : public ReorderableItem {
 public:
  explicit ListViewItem(Window*);
  ~ListViewItem() override;

 protected:
  bool CanReorder() const noexcept override;
  bool ReorderAtPointer(float pointerY, float pointerOffsetY) override;
};

}// namespace FredEmmott::GUI::Widgets