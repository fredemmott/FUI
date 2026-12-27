// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once
#include <FredEmmott/GUI_detail/immediate_detail.hpp>
#include <concepts>

#include "InternalWidgetResultMixin.hpp"
#include "WidgetlessResultMixin.hpp"

namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

struct EnabledDisabledResultMixin {};

template <class T>
concept CanEnableDisable
  = (std::derived_from<std::decay_t<T>, InternalWidgetResultMixin>
     || !std::derived_from<std::decay_t<T>, WidgetlessResultMixin>)
  && (!std::derived_from<std::decay_t<T>, EnabledDisabledResultMixin>);
/// Indicates a widget that has already been explicitly disabled or enabled
struct EnableDisableResultMixin {
  template <CanEnableDisable Self>
  auto Enabled(this Self&& self, const bool enabled = true)
    requires std::is_rvalue_reference_v<decltype(self)>
  {
    if constexpr (std::derived_from<
                    std::decay_t<Self>, InternalWidgetResultMixin>) {
      self.mWidget->SetIsDirectlyDisabled(!enabled);
    } else {
      GetCurrentNode()->SetIsDirectlyDisabled(!enabled);
    }
    return typename Self::template extended_type<EnabledDisabledResultMixin> {
      std::forward<Self>(self)};
  }

  template <CanEnableDisable Self>
  auto Disabled(this Self&& self, const bool disabled = true)
    requires std::is_rvalue_reference_v<decltype(self)>
  {
    if constexpr (std::derived_from<
                    std::decay_t<Self>, InternalWidgetResultMixin>) {
      self.mWidget->SetIsDirectlyDisabled(disabled);
    } else {
      GetCurrentNode()->SetIsDirectlyDisabled(disabled);
    }
    return typename Self::template extended_type<EnabledDisabledResultMixin> {
      std::forward<Self>(self)};
  }
};
}// namespace FredEmmott::GUI_detail::immediate_detail
