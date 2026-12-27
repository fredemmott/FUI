// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <utility>

#include "Focusable.hpp"
#include "Widget.hpp"

namespace FredEmmott::GUI::Widgets {
class NavigationViewBackButton;
class NavigationViewItem;
class NavigationViewTogglePaneButton;

class Label;

class NavigationView final : public Widget, public ISelectionContainer {
 public:
  explicit NavigationView(Window*);
  ~NavigationView() override;

  [[nodiscard]]
  Widget* GetItemsRoot() const noexcept {
    return mItemsRoot;
  }

  [[nodiscard]]
  Widget* GetFooterItemsRoot() const noexcept {
    return mFooterItemsRoot;
  }

  [[nodiscard]]
  Widget* GetHeaderItemsRoot() const noexcept {
    return mHeaderItemsRoot;
  }

  [[nodiscard]]
  Widget* GetContentRoot() const noexcept {
    return mContentInner;
  }

  void SetHeaderText(std::string_view);

  [[nodiscard]] std::vector<ISelectionItem*> GetSelectionItems()
    const noexcept override;

  void TogglePaneIsExpanded();
  void SetItemsReorderable(bool value) noexcept {
    mItemsReorderable = value;
  }
  [[nodiscard]]
  bool AreItemsReorderable() const noexcept {
    return mItemsReorderable;
  }
  bool ReorderItem(NavigationViewItem*, float pointerY, float pointerOffsetY);
  void ApplyItemReordering();
  void SetReorderResultWriter(std::function<void(bool)> writer) {
    mReorderResultWriter = std::move(writer);
  }
  void WriteReorderResult(const bool orderChanged) {
    if (mReorderResultWriter) {
      mReorderResultWriter(orderChanged);
    }
  }
  [[nodiscard]] bool HasOrderChanged() const noexcept {
    return mOrderChanged;
  }
  [[nodiscard]]
  bool ConsumeOrderChanged() noexcept {
    const auto ret = mOrderChanged;
    mOrderChanged = false;
    return ret;
  }
  [[nodiscard]]
  bool IsPaneExpanded() const noexcept {
    return mPaneIsExpanded;
  }

  [[nodiscard]]
  NavigationViewBackButton* GetBackButton() const noexcept {
    return mBackButton;
  }

  void IntegrateWithTitleBar();

 private:
  // Contains menu/NavigationViewItems
  Widget* mPane {};
  Widget* mPaneHeader {};
  Widget* mHeaderItemsRoot {};
  Widget* mItemsRoot {};
  Widget* mFooterItemsRoot {};

  NavigationViewBackButton* mBackButton {};
  NavigationViewTogglePaneButton* mTogglePaneButton {};

  // Has the rounded corner, contains header and mContentInner
  Widget* mContentOuter {};
  Label* mContentHeader {};
  // No rounded corner, just a container for child elements
  Widget* mContentInner {};

  bool mPaneIsExpanded {true};
  bool mIsTitleBarAttached {false};
  bool mItemsReorderable {};
  bool mOrderChanged {};
  std::function<void(bool)> mReorderResultWriter;
  std::vector<Widget::id_type> mItemsOrder;
};

}// namespace FredEmmott::GUI::Widgets