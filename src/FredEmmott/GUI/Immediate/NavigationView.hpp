// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Widgets/NavigationView.hpp>
#include <FredEmmott/GUI/Widgets/NavigationViewBackButton.hpp>
#include <FredEmmott/GUI/Widgets/NavigationViewItem.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/SelectionManager.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/ToolTipResultMixin.hpp>
#include <concepts>
#include <cstddef>
#include <optional>
#include <stack>
#include <unordered_map>
#include <utility>
#include <vector>

#include "FredEmmott/GUI/Widgets/NavigationViewSettingsItem.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"
#include "Result.hpp"
#include "selectable_key.hpp"

namespace FredEmmott::GUI::Immediate {}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

template <selectable_key_storage TKey>
struct NavigationViewContext : Widgets::Context {
  struct State {
    TKey mSelectedKey;
    TKey mCurrentPage;
  };
  struct BackStack : std::stack<State> {
    void erase_if(auto&& predicate) {
      std::erase_if(this->c, std::forward<decltype(predicate)>(predicate));
    }
  };
  ~NavigationViewContext() override = default;

  BackStack mBackStack;
  std::unordered_map<Widgets::Widget::id_type, TKey> mItemKeys;
  std::vector<TKey>* mReorderResult {};
  TKey* mSelectedKey {};
  TKey* mCurrentPage {};
  std::optional<State> mLastState;
  bool mPushedStateThisFrame {};
};

template <selectable_key_storage TKey>
void PushNavigationState(
  NavigationViewContext<TKey>* const context,
  Widgets::NavigationView* const widget,
  const TKey selectedKey,
  const TKey currentPage) {
  if (context->mPushedStateThisFrame) {
    return;
  }
  context->mBackStack.push({selectedKey, currentPage});
  context->mPushedStateThisFrame = true;
  widget->GetBackButton()->SetIsDirectlyDisabled(false);
}

template <class TKey>
struct NavigationViewResultMixin {
  /**
   * Enables item reordering. When `order` is non-null, it receives the current
   * order of reorderable item keys if the order changed during the composition.
   * The container must remain alive until the NavigationView scope ends.
   */
  template <class Self>
  decltype(auto) Reorderable(this Self&& self) {
    const auto widget = widget_from_result<Widgets::NavigationView>(self);
    widget->SetItemsReorderable(true);
    if constexpr (selectable_key_storage<TKey>) {
      auto context
        = widget->template GetOrCreateContext<NavigationViewContext<TKey>>();
      context->mReorderResult = nullptr;
    }
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) Reorderable(this Self&& self, std::nullptr_t) {
    return std::forward<Self>(self).Reorderable();
  }

  template <class Self, class TOutputKey>
  decltype(auto) Reorderable(this Self&& self, std::vector<TOutputKey>* order)
    requires selectable_key_storage<TKey> && std::same_as<TOutputKey, TKey>
  {
    const auto widget = widget_from_result<Widgets::NavigationView>(self);
    widget->SetItemsReorderable(true);
    auto context
      = widget->template GetOrCreateContext<NavigationViewContext<TKey>>();
    context->mReorderResult = order;
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) IntegrateWithTitleBar(this Self&& self) {
    widget_from_result<Widgets::NavigationView>(self)->IntegrateWithTitleBar();
    return std::forward<Self>(self);
  }

  [[nodiscard]] bool IsExpanded(this const auto& self) {
    return widget_from_result<const Widgets::NavigationView>(self)
      ->IsPaneExpanded();
  }

  [[nodiscard]] bool IsCollapsed(this const auto& self) {
    return !self.IsExpanded();
  }

  [[nodiscard]] bool WasReordered(this const auto& self) {
    return widget_from_result<const Widgets::NavigationView>(self)
      ->HasOrderChanged();
  }
};

// Workaround for https://github.com/microsoft/STL/issues/6171
template <class T>
struct totally_ordered_msvc_workaround_t
  : std::bool_constant<std::totally_ordered<T>> {};
template <class... Ts>
struct totally_ordered_msvc_workaround_t<std::variant<Ts...>>
  : std::bool_constant<(std::totally_ordered<Ts> && ...)> {};

}// namespace FredEmmott::GUI_detail::immediate_detail
namespace FredEmmott::GUI::Immediate {

inline void EndNavigationView() {
  GUI_detail::immediate_detail::PopParentOverride();
  auto* const nav
    = GUI_detail::immediate_detail::GetCurrentNode<Widgets::NavigationView>();
  nav->ApplyItemReordering();
  nav->WriteReorderResult(nav->ConsumeOrderChanged());
  // **NOT** calling EndWidget<NavigationView> because we created it as a
  // 'ChildlessWidget'
}

using NavigationViewResult = Result<
  &EndNavigationView,
  void,
  GUI_detail::immediate_detail::NavigationViewResultMixin<void>>;

template <selectable_key_storage TKey>
using NavigationViewResultFor = Result<
  &EndNavigationView,
  void,
  GUI_detail::immediate_detail::NavigationViewResultMixin<TKey>>;

/**
 * `selectedKey` controls the selected navigation item, while `currentPage`
 * tracks the page rendered within that item. Clicking an item sets
 * `currentPage` to its key; the back button restores both values.
 */
template <selectable_key_storage T>
NavigationViewResultFor<T> BeginNavigationView(
  T* selectedKey,
  T* currentPage,
  const ID id = ID {std::source_location::current()}) {
  using namespace ::FredEmmott::GUI_detail::immediate_detail;
  const auto w = ChildlessWidget<Widgets::NavigationView>(id);
  w->SetItemsReorderable(false);

  auto& manager = SelectionManager<T>::Get(w);
  auto ctx = w->GetOrCreateContext<NavigationViewContext<T>>();
  ctx->mSelectedKey = selectedKey;
  ctx->mCurrentPage = currentPage;
  ctx->mPushedStateThisFrame = false;
  ctx->mItemKeys.clear();
  ctx->mReorderResult = nullptr;
  w->SetReorderResultWriter([w](const bool orderChanged) {
    const auto context = w->GetContext<NavigationViewContext<T>>();
    if (!context || !context->mReorderResult) {
      return;
    }

    if (orderChanged) {
      std::vector<T> keys;
      const auto children = w->GetItemsRoot()->GetLogicalChildren();
      keys.reserve(children.size());
      for (const auto* const child: children) {
        if (
          const auto it = context->mItemKeys.find(child->GetID());
          it != context->mItemKeys.end()) {
          keys.push_back(it->second);
        }
      }
      *context->mReorderResult = std::move(keys);
    }
    context->mReorderResult = nullptr;
  });

  manager.FinalizeKeys();
  if (!ctx->mBackStack.empty() && manager.HaveChangedKeys()) {
    static constexpr bool Sortable
      = std::movable<T> && totally_ordered_msvc_workaround_t<T>::value;

    auto keys = manager.GetAllKeys();
    if constexpr (Sortable) {
      std::ranges::sort(keys);
    }

    ctx->mBackStack.erase_if([&keys](auto&& key) {
      if constexpr (Sortable) {
        return !std::ranges::binary_search(keys, key.mSelectedKey);
      } else {
        return !std::ranges::contains(keys, key.mSelectedKey);
      }
    });
    w->GetBackButton()->SetIsDirectlyDisabled(ctx->mBackStack.empty());
  }

  if (const auto back = w->GetBackButton(); back->ConsumeWasActivated()) {
    FUI_ASSERT(!ctx->mBackStack.empty());
    *selectedKey = ctx->mBackStack.top().mSelectedKey;
    *currentPage = ctx->mBackStack.top().mCurrentPage;
    ctx->mBackStack.pop();
    back->SetIsDirectlyDisabled(ctx->mBackStack.empty());
    ctx->mLastState =
      typename NavigationViewContext<T>::State {*selectedKey, *currentPage};
  } else {
    if (
      ctx->mLastState
      && (ctx->mLastState->mSelectedKey != *selectedKey || ctx->mLastState->mCurrentPage != *currentPage)) {
      PushNavigationState(
        ctx, w, ctx->mLastState->mSelectedKey, ctx->mLastState->mCurrentPage);
    }
    ctx->mLastState =
      typename NavigationViewContext<T>::State {*selectedKey, *currentPage};
  }

  const auto oldKey = *selectedKey;
  const auto oldCurrentPage = *currentPage;
  manager.BeginContainer(selectedKey);
  if (*selectedKey != oldKey) {
    PushNavigationState(ctx, w, oldKey, oldCurrentPage);
  }
  ctx->mLastState =
    typename NavigationViewContext<T>::State {*selectedKey, *currentPage};
  PushParentOverride(w->GetItemsRoot());
  return {w};
}

template <selectable_key_storage T>
NavigationViewResultFor<T> BeginNavigationView(
  T* selectedKey,
  const ID id = ID {std::source_location::current()}) {
  return BeginNavigationView(selectedKey, selectedKey, id);
}

inline void EndNavigationViewContent() {
  GUI_detail::immediate_detail::PopParentOverride();
}

using NavigationViewContentResult = Result<
  &EndNavigationViewContent,
  void,
  GUI_detail::immediate_detail::WidgetlessResultMixin>;

inline NavigationViewContentResult BeginNavigationViewContent() {
  using namespace ::FredEmmott::GUI_detail::immediate_detail;
  const auto nav = GetCurrentParentNode()// navigation items
                     ->GetStructuralParent()// pane
                     ->GetStructuralParent<Widgets::NavigationView>();
  PushParentOverride(nav->GetContentRoot());
  return {};
}

inline void EndNavigationViewItem() {
  EndNavigationViewContent();
}

using NavigationViewItemResult
  = Result<nullptr, bool, GUI_detail::immediate_detail::ToolTipResultMixin>;

using BeginNavigationViewItemResult = Result<
  &EndNavigationViewContent,
  bool,
  GUI_detail::immediate_detail::ToolTipResultMixin,
  GUI_detail::immediate_detail::ConditionallyScopeableResultMixin>;

}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

template <selectable_key T>
[[nodiscard]]
bool RegisterNavigationViewItem(
  const T key,
  Widgets::NavigationViewItem* const w,
  const std::string_view headerText) {
  const auto nav = static_cast<Widgets::NavigationView*>(
    w->GetSelectionContainer()->GetWidget());
  const auto reorderable = nav->AreItemsReorderable()
    && GetCurrentParentNode() == nav->GetItemsRoot();
  w->SetReorderable(reorderable);

  using TS = selectable_key_storage_t<std::decay_t<T>>;
  const auto storageKey = [&] {
    if constexpr (can_make_selectable_key<T>) {
      return selectable_key_traits<std::decay_t<T>>::to_key(key);
    } else {
      return key;
    }
  }();
  const auto selectedThisFrame = SelectionManager<TS>::BeginItem(key, w);
  const auto context = nav->GetContext<NavigationViewContext<TS>>();
  FUI_ASSERT(context && context->mSelectedKey && context->mCurrentPage);
  if (selectedThisFrame && *context->mCurrentPage != storageKey) {
    PushNavigationState(
      context, nav, *context->mSelectedKey, *context->mCurrentPage);
    *context->mCurrentPage = storageKey;
    context->mLastState = typename NavigationViewContext<TS>::State {
      *context->mSelectedKey, storageKey};
  }
  if (reorderable) {
    FUI_ASSERT(context);
    context->mItemKeys.insert_or_assign(w->GetID(), storageKey);
  }
  if (!w->IsSelected()) {
    return false;
  }
  nav->SetHeaderText(headerText);
  return true;
}

}// namespace FredEmmott::GUI_detail::immediate_detail
namespace FredEmmott::GUI::Immediate {

template <selectable_key T>
NavigationViewItemResult NavigationViewItem(
  const T key,
  const std::string_view icon,
  const std::string_view label,
  const std::string_view headerText,
  const ID id = ID {std::source_location::current()}) {
  const auto w = GUI_detail::immediate_detail::ChildlessWidget<
                   Widgets::NavigationViewItem>(id)
                   ->SetIcon(icon)
                   ->SetText(label);
  const auto selected
    = GUI_detail::immediate_detail::RegisterNavigationViewItem(
      key, w, headerText);
  return {w, selected};
}

template <selectable_key T>
NavigationViewItemResult NavigationViewItem(
  const T key,
  const std::string_view icon,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  return NavigationViewItem(key, icon, label, label, id);
}

template <selectable_key T>
BeginNavigationViewItemResult BeginNavigationViewItem(
  const T key,
  const std::string_view icon,
  const std::string_view label,
  const std::string_view headerText,
  const ID id = ID {std::source_location::current()}) {
  const auto item = NavigationViewItem(key, icon, label, headerText, id);
  const auto w = GUI_detail::immediate_detail::widget_from_result<
    Widgets::NavigationViewItem>(item);
  const auto selected = item.GetValue();
  if (selected) {
    std::ignore = BeginNavigationViewContent();
  }
  return {w, selected};
}

/** A NavigationViewItem with the fancy spinning gear on click/release
 *
 * The *only* difference to a normal NavigationViewItem is the spinning
 * animation.
 */
template <selectable_key T>
BeginNavigationViewItemResult BeginNavigationViewSettingsItem(
  const T key,
  const std::string_view label = "Settings",
  const std::string_view headerText = "Settings",
  const ID id = ID {std::source_location::current()}) {
  const auto w = GUI_detail::immediate_detail::ChildlessWidget<
                   Widgets::NavigationViewSettingsItem>(id)
                   ->SetText(label);
  const auto selected
    = GUI_detail::immediate_detail::RegisterNavigationViewItem(
      key, w, headerText);
  if (selected) {
    std::ignore = BeginNavigationViewContent();
  }
  return {w, selected};
}

inline void EndNavigationViewSettingsItem() {
  EndNavigationViewItem();
}

template <selectable_key T>
BeginNavigationViewItemResult BeginNavigationViewItem(
  const T key,
  const std::string_view icon,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  return BeginNavigationViewItem(key, icon, label, label, id);
}

inline void EndNavigationViewFooterItems() {
  GUI_detail::immediate_detail::PopParentOverride();
}

inline void EndNavigationViewHeaderItems() {
  GUI_detail::immediate_detail::PopParentOverride();
}

inline Result<
  &EndNavigationViewFooterItems,
  void,
  GUI_detail::immediate_detail::WidgetlessResultMixin>
BeginNavigationViewFooterItems() {
  using namespace ::FredEmmott::GUI_detail::immediate_detail;
  const auto nav = GetCurrentParentNode()// non-footer items
                     ->GetStructuralParent()// pane
                     ->GetStructuralParent<Widgets::NavigationView>();
  PushParentOverride(nav->GetFooterItemsRoot());
  return {};
}

inline Result<
  &EndNavigationViewHeaderItems,
  void,
  GUI_detail::immediate_detail::WidgetlessResultMixin>
BeginNavigationViewHeaderItems() {
  using namespace ::FredEmmott::GUI_detail::immediate_detail;
  const auto nav = GetCurrentParentNode()// non-footer items
                     ->GetStructuralParent()// pane
                     ->GetStructuralParent<Widgets::NavigationView>();
  PushParentOverride(nav->GetHeaderItemsRoot());
  return {};
}

}// namespace FredEmmott::GUI::Immediate