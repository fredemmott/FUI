// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/MenuFlyout.hpp>
#include <FredEmmott/GUI/Immediate/Result.hpp>
#include <FredEmmott/GUI/Widgets/AppBarButton.hpp>
#include <FredEmmott/GUI/Widgets/CommandBar.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/ToolTipResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>
#include <FredEmmott/GUI_detail/widget_detail.hpp>

#include "ID.hpp"

namespace FredEmmott::GUI::Immediate {

}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

struct AppBarButtonFlyoutContext : Widgets::Context {
  bool mIsOpen {false};
};

}// namespace FredEmmott::GUI_detail::immediate_detail
namespace FredEmmott::GUI::Immediate {

using AppBarButtonResult = Result<
  nullptr,
  bool,
  immediate_detail::ToolTipResultMixin>;

using AppBarButtonFlyoutResult = Result<
  &EndMenuFlyout,
  bool,
  immediate_detail::ConditionallyScopeableResultMixin>;

}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

inline AppBarButtonFlyoutResult BeginAppBarFlyoutButtonWithOpenFlag(
  Widgets::AppBarButton* const widget,
  const bool wasActivated,
  bool* const open) {
  if (open && wasActivated) {
    *open = true;
  }
  widget->SetHasFlyout(open != nullptr);
  widget->SetIsFlyoutOpen(open && *open);
  if (!open) {
    return {widget, false};
  }
  const auto anchorContext
    = widget->GetContext<Widgets::widget_detail::PopupAnchorContext>();
  if (
    anchorContext && anchorContext->mCloseRequests
    && (anchorContext->mCloseRequests->mCloseParentPopupRequested
        || anchorContext->mCloseRequests->mCloseAttachedPopupRequested)) {
    *open = false;
    widget->SetIsFlyoutOpen(false);
  }

  const auto flyout = BeginAppBarButtonMenuFlyout(
    widget,
    open,
    wasActivated,
    ID {"AppBarButtonFlyout"}.Mixin(ID {widget->GetID()}));
  widget->SetIsFlyoutOpen(*open);
  return {widget, static_cast<bool>(flyout)};
}

inline AppBarButtonFlyoutResult BeginAppBarFlyoutButtonWithContext(
  Widgets::AppBarButton* const widget,
  const bool wasActivated) {
  const auto context
    = widget->GetOrCreateContext<AppBarButtonFlyoutContext>();
  const auto anchorContext
    = widget->GetContext<Widgets::widget_detail::PopupAnchorContext>();
  const bool closeRequested
    = anchorContext && anchorContext->mCloseRequests
    && (anchorContext->mCloseRequests->mCloseParentPopupRequested
        || anchorContext->mCloseRequests->mCloseAttachedPopupRequested);
  if (closeRequested) {
    context->mIsOpen = false;
  } else if (wasActivated) {
    context->mIsOpen = true;
  }

  widget->SetHasFlyout(true);
  widget->SetIsFlyoutOpen(context->mIsOpen);
  auto flyout = BeginAppBarButtonMenuFlyout(
    widget,
    &context->mIsOpen,
    wasActivated,
    ID {"AppBarButtonFlyout"}.Mixin(ID {widget->GetID()}));
  widget->SetIsFlyoutOpen(context->mIsOpen);
  return {widget, flyout.GetValue()};
}

}// namespace FredEmmott::GUI_detail::immediate_detail
namespace FredEmmott::GUI::Immediate {

[[nodiscard]]
inline AppBarButtonResult AppBarButton(
  const std::string_view glyph,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  const auto w = immediate_detail::ChildlessWidget<Widgets::AppBarButton>(id);
  w->SetGlyph(glyph);
  w->SetLabel(label);

  for (
    auto* parent = w->GetLogicalParentOrNull(); parent;
    parent = parent->GetLogicalParentOrNull()) {
    if (const auto commandBar = dynamic_cast<Widgets::CommandBar*>(parent)) {
      commandBar->InvokeAppBarButtonIfOverflowActivated(w);
      break;
    }
  }

  return {w, w->ConsumeWasActivated()};
}

[[nodiscard]]
inline AppBarButtonFlyoutResult BeginAppBarFlyoutButton(
  const std::string_view glyph,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  const auto button = AppBarButton(glyph, label, id);
  const auto widget
    = immediate_detail::widget_from_result<Widgets::AppBarButton>(button);
  return immediate_detail::BeginAppBarFlyoutButtonWithContext(
    widget, button.GetValue());
}

[[nodiscard]]
inline AppBarButtonFlyoutResult BeginAppBarFlyoutButton(
  bool* open,
  const std::string_view glyph,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  const auto button = AppBarButton(glyph, label, id);
  const auto widget
    = immediate_detail::widget_from_result<Widgets::AppBarButton>(button);
  return immediate_detail::BeginAppBarFlyoutButtonWithOpenFlag(
    widget, button.GetValue(), open);
}

}// namespace FredEmmott::GUI::Immediate