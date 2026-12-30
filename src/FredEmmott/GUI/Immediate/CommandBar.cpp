// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "CommandBar.hpp"

#include <FredEmmott/GUI/assert.hpp>
#include <FredEmmott/GUI/Widgets/CommandBarSecondaryItemsButton.hpp>

#include "MenuFlyout.hpp"

namespace FredEmmott::GUI_detail::immediate_detail {
thread_local bool tIsCommandBarOpen {};
}

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;

CommandBarResult BeginCommandBar(const ID id) {
  FUI_ASSERT(
    !GUI_detail::immediate_detail::tIsCommandBarOpen,
    "CommandBars can not be nested");
  auto* const widget = immediate_detail::BeginWidget<Widgets::CommandBar>(id);
  GUI_detail::immediate_detail::tIsCommandBarOpen = true;
  return {widget};
}

CommandBarSecondaryItemsResult BeginCommandBarSecondaryItems() {
  const auto commandBar
    = immediate_detail::GetCurrentParentNode<Widgets::CommandBar>();
  FUI_ASSERT(
    commandBar,
    "BeginCommandBarSecondaryItems requires an open CommandBar");
  const auto button = commandBar->GetSecondaryItemsButton();
  auto isOpen = button->IsMenuOpen();
  if (button->ConsumeWasActivated()) {
    isOpen = !isOpen;
  }
  button->SetMenuOpen(isOpen);

  const auto popupID = ID {"CommandBarSecondaryItems"}.Mixin(
    ID {"CommandBarSecondaryItemsButton"});
  immediate_detail::tStack.back().mNewSiblings.push_back(button);
  const auto flyout = BeginMenuFlyout(&isOpen, popupID);
  button->SetMenuOpen(isOpen);
  return {flyout.GetValue()};
}

void EndCommandBarSecondaryItems() {
  EndMenuFlyout();
}

void EndCommandBar() {
  immediate_detail::EndWidget<Widgets::CommandBar>(
    [](
      Widgets::CommandBar* const commandBar,
      const std::vector<Widgets::Widget*>& children) {
      commandBar->SetLogicalChildren(children);
    });
  GUI_detail::immediate_detail::tIsCommandBarOpen = false;
}

}// namespace FredEmmott::GUI::Immediate
