// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "ListView.hpp"

#include <FredEmmott/GUI/StyleClass.hpp>
#include <FredEmmott/GUI/Widgets/ReorderableItems.hpp>

namespace FredEmmott::GUI::Widgets {
namespace {

constexpr LiteralStyleClass ListViewStyleClass {"Immediate/ListView"};
constexpr LiteralStyleClass ListViewItemStyleClass {"Immediate/ListView/Item"};

const ImmutableStyle& ListViewStyle() {
  static const ImmutableStyle ret {
    Style().FlexDirection(FlexDirection::Column).AlignItems(Align::Stretch),
  };
  return ret;
}

const ImmutableStyle& ListViewItemStyle() {
  static const ImmutableStyle ret {Style().AlignSelf(Align::Stretch)};
  return ret;
}

}// namespace

ListView::ListView(Window* const window)
  : Widget(window, ListViewStyleClass, ListViewStyle()) {}

ListView::~ListView() = default;

bool ListView::Reorder(
  ListViewItem* const dragged,
  const float pointerY,
  const float pointerOffsetY) {
  if (!mItemsReorderable) {
    return false;
  }

  return GUI_detail::widget_detail::ReorderItems(
    this,
    this->GetLogicalChildren(),
    dragged,
    pointerY,
    pointerOffsetY,
    [this](
      const size_t from,
      const size_t to,
      const std::vector<Widget*>& children) {
      if (mMoveCallback) {
        mMoveCallback(from, to);
      }
      mItemsOrder.clear();
      mItemsOrder.reserve(children.size());
      for (const auto* const child: children) {
        mItemsOrder.push_back(child->GetID());
      }
    });
}

void ListView::ApplyItemReordering() {
  if (!mItemsReorderable) {
    mItemsOrder.clear();
    return;
  }
  GUI_detail::widget_detail::ApplyItemOrder(this, mItemsOrder);
}

ListViewItem::ListViewItem(Window* const window)
  : ReorderableItem(
      window,
      ListViewItemStyleClass,
      ListViewItemStyle(),
      true) {}

ListViewItem::~ListViewItem() = default;

bool ListViewItem::CanReorder() const noexcept {
  const auto* const root
    = dynamic_cast<const ListView*>(this->GetStructuralParentOrNull());
  return root && root->AreItemsReorderable();
}

bool ListViewItem::ReorderAtPointer(
  const float pointerY,
  const float pointerOffsetY) {
  auto* const root
    = dynamic_cast<ListView*>(this->GetStructuralParentOrNull());
  if (!root) {
    return false;
  }
  return root->Reorder(this, pointerY, pointerOffsetY);
}

}// namespace FredEmmott::GUI::Widgets