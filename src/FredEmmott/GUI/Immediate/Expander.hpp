// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Widgets/Expander.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>

#include "Result.hpp"

namespace FredEmmott::GUI::Immediate {

inline void EndExpander() {}

inline void EndExpanderHeader() {
  GUI_detail::immediate_detail::PopParentOverride();
}

inline void EndExpanderContent() {
  GUI_detail::immediate_detail::PopParentOverride();
}

using ExpanderResult = Result<&EndExpander>;
using ExpanderHeaderResult
  = Result<
    &EndExpanderHeader,
    void,
    GUI_detail::immediate_detail::WidgetlessResultMixin>;
using ExpanderContentResult = Result<
  &EndExpanderContent,
  bool,
  GUI_detail::immediate_detail::WidgetlessResultMixin,
  GUI_detail::immediate_detail::ConditionallyScopeableResultMixin>;

}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

inline Widgets::Expander* GetCurrentExpander() {
  auto* expander = GetCurrentNode<Widgets::Expander>();
  if (!expander) {
    if (const auto parent = GetCurrentParentNode()) {
      expander = parent->GetStructuralParent<Widgets::Expander>();
    }
  }
  return expander;
}

}// namespace FredEmmott::GUI_detail::immediate_detail
namespace FredEmmott::GUI::Immediate {

inline ExpanderHeaderResult BeginExpanderHeader() {
  using namespace ::FredEmmott::GUI_detail::immediate_detail;
  const auto expander = GetCurrentExpander();
  FUI_ASSERT(expander);
  PushParentOverride(expander->GetHeaderRoot());
  return {};
}

inline ExpanderContentResult BeginExpanderContent() {
  using namespace ::FredEmmott::GUI_detail::immediate_detail;
  const auto expander = GetCurrentExpander();
  FUI_ASSERT(expander);
  if (!expander->IsExpanded()) {
    return {false};
  }
  PushParentOverride(expander->GetContentRoot());
  return {true};
}

inline ExpanderResult BeginExpander(
  bool* isExpanded = nullptr,
  const ID id = ID {std::source_location::current()}) {
  using namespace ::FredEmmott::GUI_detail::immediate_detail;
  const auto expander = ChildlessWidget<Widgets::Expander>(id);

  const bool wasActivated = expander->GetHeader()->ConsumeWasActivated();
  if (isExpanded) {
    if (wasActivated) {
      *isExpanded = expander->IsExpanded();
    } else {
      expander->SetIsExpanded(*isExpanded);
    }
  }

  return {expander};
}

}// namespace FredEmmott::GUI::Immediate
