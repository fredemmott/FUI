// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/MenuFlyout.hpp>
#include <FredEmmott/GUI/Immediate/Result.hpp>
#include <FredEmmott/GUI/Widgets/AppBarButton.hpp>
#include <FredEmmott/GUI/Widgets/CommandBar.hpp>
#include <FredEmmott/GUI/detail/immediate/ToolTipResultMixin.hpp>
#include <FredEmmott/GUI/detail/immediate/Widget.hpp>
#include <FredEmmott/GUI/detail/widget_detail.hpp>

#include "ID.hpp"

namespace FredEmmott::GUI::Immediate {

namespace immediate_detail {

struct AppBarButtonFlyoutContext : Widgets::Context {
  bool mIsOpen {false};
};

struct AppBarButtonResultMixin {
  template <class Self>
  decltype(auto) Compact(this Self&& self, const bool compact = true) {
    const auto w = immediate_detail::GetCurrentNode<Widgets::AppBarButton>();
    w->SetIsCompact(compact);
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) Flyout(this Self&& self, bool* open) {
    const auto w = immediate_detail::GetCurrentNode<Widgets::AppBarButton>();
    if (open && self.GetValue()) {
      *open = true;
    }
    w->SetHasFlyout(open != nullptr);
    w->SetIsFlyoutOpen(open && *open);
    return std::forward<Self>(self);
  }

  template <class Self>
  auto Flyout(this Self&& self) {
    const auto w = immediate_detail::GetCurrentNode<Widgets::AppBarButton>();
    const auto context
      = w->GetOrCreateContext<immediate_detail::AppBarButtonFlyoutContext>();
    const auto anchorContext
      = w->GetContext<Widgets::widget_detail::PopupAnchorContext>();
    const bool closeRequested
      = anchorContext && anchorContext->mCloseRequests
      && (anchorContext->mCloseRequests->mCloseParentPopupRequested
          || anchorContext->mCloseRequests->mCloseAttachedPopupRequested);
    if (closeRequested) {
      context->mIsOpen = false;
    } else if (self.GetValue()) {
      context->mIsOpen = true;
    }
    w->SetHasFlyout(true);
    w->SetIsFlyoutOpen(context->mIsOpen);
    auto flyout = BeginMenuFlyout(
      &context->mIsOpen, ID {"AppBarButtonFlyout"}.Mixin(ID {w->GetID()}));
    w->SetIsFlyoutOpen(context->mIsOpen);
    return flyout;
  }
};

}// namespace immediate_detail

using AppBarButtonResult = Result<
  nullptr,
  bool,
  immediate_detail::ToolTipResultMixin,
  immediate_detail::AppBarButtonResultMixin>;

namespace immediate_detail {

template <class TButtonResult>
MenuFlyoutResult BeginAppBarFlyoutButtonWithOpenFlag(
  TButtonResult&& button,
  bool* const open) {
  const auto widget = GetCurrentNode<Widgets::AppBarButton>();
  button.Flyout(open);
  if (!open) {
    return false;
  }

  const auto anchorContext
    = widget->GetContext<Widgets::widget_detail::PopupAnchorContext>();
  if (
    anchorContext && anchorContext->mCloseRequests
    && (anchorContext->mCloseRequests->mCloseParentPopupRequested
        || anchorContext->mCloseRequests->mCloseAttachedPopupRequested)) {
    *open = false;
    widget->SetIsFlyoutOpen(false);
    return false;
  }

  const auto flyout = BeginMenuFlyout(
    open, ID {"AppBarButtonFlyout"}.Mixin(ID {widget->GetID()}));
  widget->SetIsFlyoutOpen(*open);
  return flyout;
}

}// namespace immediate_detail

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
inline MenuFlyoutResult BeginAppBarFlyoutButton(AppBarButtonResult button) {
  return button.Flyout();
}

[[nodiscard]]
inline MenuFlyoutResult BeginAppBarFlyoutButton(
  AppBarButtonResult button,
  bool* open) {
  return immediate_detail::BeginAppBarFlyoutButtonWithOpenFlag(button, open);
}

[[nodiscard]]
inline MenuFlyoutResult BeginAppBarFlyoutButton(
  const std::string_view glyph,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  return BeginAppBarFlyoutButton(AppBarButton(glyph, label, id));
}

[[nodiscard]]
inline MenuFlyoutResult BeginAppBarFlyoutButton(
  bool* open,
  const std::string_view glyph,
  const std::string_view label,
  const ID id = ID {std::source_location::current()}) {
  return BeginAppBarFlyoutButton(AppBarButton(glyph, label, id), open);
}

}// namespace FredEmmott::GUI::Immediate