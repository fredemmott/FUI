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
#include <stack>
#include <unordered_map>
#include <utility>
#include <vector>

#include "FredEmmott/GUI/Widgets/NavigationViewSettingsItem.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"
#include "Result.hpp"
#include "selectable_key.hpp"

namespace FredEmmott::GUI::Immediate {

}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

template <selectable_key_storage TKey>
struct NavigationViewContext : Widgets::Context {
  struct BackStack : std::stack<TKey> {
    void erase_if(auto&& predicate) {
      std::erase_if(this->c, std::forward<decltype(predicate)>(predicate));
    }
  };
  ~NavigationViewContext() override = default;

  BackStack mBackStack;
  std::unordered_map<Widgets::Widget::id_type, TKey> mItemKeys;
  std::vector<TKey>* mReorderResult {};
};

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
  decltype(auto) Reorderable(
    this Self&& self,
    std::vector<TOutputKey>* order)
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

template <selectable_key_storage T>
NavigationViewResultFor<T> BeginNavigationView(
  T* selectedKey,
  const ID id = ID {std::source_location::current()}) {
  using namespace ::FredEmmott::GUI_detail::immediate_detail;
  const auto w = ChildlessWidget<Widgets::NavigationView>(id);
  w->SetItemsReorderable(false);

  auto& manager = SelectionManager<T>::Get(w);
  auto ctx = w->GetOrCreateContext<NavigationViewContext<T>>();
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
        if (const auto it = context->mItemKeys.find(child->GetID());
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
        return !std::ranges::binary_search(keys, key);
      } else {
        return !std::ranges::contains(keys, key);
      }
    });
    w->GetBackButton()->SetIsDirectlyDisabled(ctx->mBackStack.empty());
  }

  if (const auto back = w->GetBackButton(); back->ConsumeWasActivated()) {
    FUI_ASSERT(!ctx->mBackStack.empty());
    *selectedKey = ctx->mBackStack.top();
    ctx->mBackStack.pop();
    back->SetIsDirectlyDisabled(ctx->mBackStack.empty());
  }

  const auto oldKey = *selectedKey;
  manager.BeginContainer(selectedKey);
  if (*selectedKey != oldKey) {
    w->GetOrCreateContext<NavigationViewContext<T>>()->mBackStack.push(oldKey);
    w->GetBackButton()->SetIsDirectlyDisabled(false);
  }
  PushParentOverride(w->GetItemsRoot());
  return {w};
}

inline void EndNavigationViewItem() {
  GUI_detail::immediate_detail::PopParentOverride();
}

using NavigationViewItemResult = Result<
  &EndNavigationViewItem,
  bool,
  GUI_detail::immediate_detail::ToolTipResultMixin,
  GUI_detail::immediate_detail::ConditionallyScopeableResultMixin>;

}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

template <selectable_key T>
NavigationViewItemResult BeginNavigationViewItemImpl(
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
  if (reorderable) {
    const auto context = nav->GetContext<NavigationViewContext<TS>>();
    FUI_ASSERT(context);
    context->mItemKeys.insert_or_assign(w->GetID(), storageKey);
  }
  if (!w->IsSelected()) {
    return {w, false};
  }
  if (selectedThisFrame) {
    nav->SetHeaderText(headerText);
  }

  PushParentOverride(nav->GetContentRoot());
  return {w, true};
}

}// namespace FredEmmott::GUI_detail::immediate_detail
namespace FredEmmott::GUI::Immediate {

template <selectable_key T>
NavigationViewItemResult BeginNavigationViewItem(
  const T key,
  const std::string_view icon,
  const std::string_view label,
  const std::string_view headerText,
  const ID id = ID {std::source_location::current()}) {
  const auto w
    = GUI_detail::immediate_detail::ChildlessWidget<Widgets::NavigationViewItem>(id)
        ->SetIcon(icon)
        ->SetText(label);
  return GUI_detail::immediate_detail::BeginNavigationViewItemImpl(
    key, w, headerText);
}

/** A NavigationViewItem with the fancy spinning gear on click/release
 *
 * The *only* difference to a normal NavigationViewItem is the spinning
 * animation.
 */
template <selectable_key T>
NavigationViewItemResult BeginNavigationViewSettingsItem(
  const T key,
  const std::string_view label = "Settings",
  const std::string_view headerText = "Settings",
  const ID id = ID {std::source_location::current()}) {
  const auto w
    = GUI_detail::immediate_detail::ChildlessWidget<Widgets::NavigationViewSettingsItem>(id)
        ->SetText(label);
  return GUI_detail::immediate_detail::BeginNavigationViewItemImpl(
    key, w, headerText);
}

inline void EndNavigationViewSettingsItem() {
  EndNavigationViewItem();
}

template <selectable_key T>
NavigationViewItemResult BeginNavigationViewItem(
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