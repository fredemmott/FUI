// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "MenuFlyout.hpp"

#include <algorithm>
#include <vector>

#include "FredEmmott/GUI/Immediate/AppBarButton.hpp"
#include "FredEmmott/GUI/StaticTheme/MenuFlyout.hpp"
#include "FredEmmott/GUI/Widgets/AppBarButton.hpp"
#include "FredEmmott/GUI/Widgets/CommandBar.hpp"
#include "FredEmmott/GUI/Widgets/MenuFlyoutItem.hpp"
#include "FredEmmott/GUI/Widgets/MenuFlyoutSubItem.hpp"
#include "FredEmmott/GUI/Widgets/PopupWindow.hpp"
#include "FredEmmott/GUI/Widgets/ToggleMenuFlyoutItem.hpp"
#include "FredEmmott/GUI/Windows/Win32Window.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"
#include "FredEmmott/GUI_detail/widget_detail.hpp"
#include "FredEmmott/GUI_detail/widget_detail/CommandBarContext.hpp"
#include "PopupWindow.hpp"

namespace FredEmmott::GUI::Immediate {

namespace {

constexpr LiteralStyleClass MenuFlyoutStyleClass {"MenuFlyout"};
constexpr LiteralStyleClass MenuFlyoutSeparatorStyleClass {
  "MenuFlyout/Separator"};

Widgets::CommandBar* GetCommandBar(Widgets::Widget* widget) {
  for (
    auto* parent = widget->GetLogicalParentOrNull(); parent;
    parent = parent->GetLogicalParentOrNull()) {
    if (const auto commandBar = dynamic_cast<Widgets::CommandBar*>(parent)) {
      return commandBar;
    }
  }
  return nullptr;
}

template <typename Callback>
void ForEachCommandBarAppBarButton(
  Widgets::Widget* const parent, Callback&& callback) {
  for (auto* const child: parent->GetStructuralChildren()) {
    if (auto* const button = dynamic_cast<Widgets::AppBarButton*>(child)) {
      callback(button);
    }
    if (!dynamic_cast<Widgets::PopupWindow*>(child)) {
      ForEachCommandBarAppBarButton(child, callback);
    }
  }
}

void CloseAppBarButtonFlyout(Widgets::AppBarButton* const widget) {
  if (
    const auto context = widget->GetContext<
      GUI_detail::immediate_detail::AppBarButtonFlyoutContext>()) {
    context->mIsOpen = false;
  }
  widget->SetIsFlyoutOpen(false);

  const auto popupID
    = ID {"AppBarButtonFlyout"}.Mixin(ID {widget->GetID()});
  const auto parent = widget->GetStructuralParentOrNull();
  if (!parent) {
    return;
  }
  for (const auto child: parent->GetStructuralChildren()) {
    const auto popup = dynamic_cast<Widgets::PopupWindow*>(child);
    if (!popup || popup->GetID() != popupID.GetValue()) {
      continue;
    }
    immediate_detail::CloseMenuFlyoutSubmenus(
      popup->GetWindow()->GetRootWidget());
    popup->GetWindow()->RequestStop();
    popup->GetWindow()->Hide();
    return;
  }
}

void CloseActiveCommandBarFlyout(
  Widgets::CommandBar* const commandBar,
  const Immediate::ID::value_type activeCommandID) {
  ForEachCommandBarAppBarButton(
    commandBar,
    [commandBar, activeCommandID](Widgets::AppBarButton* button) {
      if (
        GUI_detail::widget_detail::GetCommandBarCommandID(button, commandBar)
        == activeCommandID) {
        CloseAppBarButtonFlyout(button);
      }
    });
}

bool SelectCommandBarFlyout(
  Widgets::AppBarButton* const button,
  const bool wasActivated,
  bool* const open) {
  const auto commandBar = GetCommandBar(button);
  if (!commandBar) {
    return true;
  }

  using FlyoutState = GUI_detail::menu_flyout_detail::State;
  const auto state = commandBar->GetOrCreateContext<FlyoutState>();
  const auto commandID = GUI_detail::widget_detail::GetCommandBarCommandID(
    button, commandBar);
  const auto activeCommandID = state->GetActiveSubmenu();

  if (wasActivated) {
    if (activeCommandID && *activeCommandID != commandID) {
      CloseActiveCommandBarFlyout(commandBar, *activeCommandID);
    }
    state->SetActiveSubmenu(commandID);
    return true;
  }

  if (activeCommandID && *activeCommandID != commandID) {
    *open = false;
    CloseAppBarButtonFlyout(button);
    return false;
  }

  state->SetActiveSubmenu(commandID);
  return true;
}

void ClearCommandBarFlyout(
  Widgets::AppBarButton* const button, const bool open) {
  if (open) {
    return;
  }
  const auto commandBar = GetCommandBar(button);
  const auto state = commandBar
    ? commandBar->GetContext<GUI_detail::menu_flyout_detail::State>()
    : nullptr;
  if (state) {
    state->CloseSubmenu(GUI_detail::widget_detail::GetCommandBarCommandID(
      button, commandBar));
  }
}

void CloseMenuFlyoutSubmenus(Widgets::Widget* const anchor, const ID popupID) {
  const auto parent = anchor ? anchor->GetStructuralParentOrNull() : nullptr;
  if (!parent) {
    return;
  }
  for (const auto child: parent->GetStructuralChildren()) {
    const auto popup = dynamic_cast<Widgets::PopupWindow*>(child);
    if (!popup || popup->GetID() != popupID.GetValue()) {
      continue;
    }
    immediate_detail::CloseMenuFlyoutSubmenus(
      popup->GetWindow()->GetRootWidget());
    return;
  }
}

bool BeginMenuFlyoutImpl(
  const ID id,
  const Point initialPositionOffset,
  Widgets::AppBarButton* const appBarButton = nullptr,
  const bool wasActivated = false,
  bool* const open = nullptr) {
  auto* const anchor = immediate_detail::GetCurrentNode();
  if (
    appBarButton && !SelectCommandBarFlyout(appBarButton, wasActivated, open)) {
    return false;
  }
  if (!BeginBasicPopupWindow(initialPositionOffset, id)) {
    CloseMenuFlyoutSubmenus(anchor, id);
    return false;
  }

  immediate_detail::MarkCurrentPopupWindowAsMenuFlyout();
  immediate_detail::BeginWidget<Widgets::Widget>(
    ID {0}, MenuFlyoutStyleClass, StaticTheme::MenuFlyout::MenuFlyoutStyle());

  return true;
}

void AppendMenuFlyoutItems(
  std::vector<Widgets::MenuFlyoutItem*>& out,
  Widgets::Widget* widget) {
  if (const auto item = dynamic_cast<Widgets::MenuFlyoutItem*>(widget)) {
    out.push_back(item);
    return;
  }
  if (!dynamic_cast<Widgets::widget_detail::IMetaContainer*>(widget)) {
    return;
  }
  for (const auto child: widget->GetLogicalChildren()) {
    AppendMenuFlyoutItems(out, child);
  }
}

bool ConsumeAndCloseMenuFlyoutItem(Widgets::Widget* const item) {
  const auto activated = item->ConsumeWasActivated();
  if (activated) {
    immediate_detail::CloseMenuFlyoutHierarchy();
  }
  return activated;
}

}// namespace

}// namespace FredEmmott::GUI::Immediate

namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;

void CloseMenuFlyoutSubmenus(Widgets::Widget* const widget) {
  if (!widget) {
    return;
  }
  if (
    const auto state
    = widget->GetContext<FredEmmott::GUI_detail::menu_flyout_detail::State>()) {
    state->CloseAllSubmenus();
  }
  for (const auto child: widget->GetStructuralChildren()) {
    CloseMenuFlyoutSubmenus(child);
    if (const auto popup = dynamic_cast<Widgets::PopupWindow*>(child)) {
      popup->GetWindow()->RequestStop();
      popup->GetWindow()->Hide();
      CloseMenuFlyoutSubmenus(popup->GetWindow()->GetRootWidget());
    }
  }
}

}// namespace FredEmmott::GUI_detail::immediate_detail

namespace FredEmmott::GUI::Immediate {

MenuFlyoutResult BeginMenuFlyout(const ID id) {
  return BeginMenuFlyoutImpl(id, {});
}

void EndMenuFlyout() {
  auto* const menu = immediate_detail::GetCurrentParentNode();
  immediate_detail::EndWidget();

  const auto children = menu->GetLogicalChildren();
  std::vector<Widgets::MenuFlyoutItem*> menuItems;
  for (const auto child: children) {
    AppendMenuFlyoutItems(menuItems, child);
  }
  const bool hasGlyphColumn = std::ranges::any_of(
    menuItems, [](const auto item) { return item->HasGlyph(); });
  for (const auto item: menuItems) {
    item->SetGlyphColumnVisible(hasGlyphColumn);
  }

  const auto win32 = static_cast<Win32Window*>(immediate_detail::tWindow);

  EndBasicPopupWindow();

  const auto hwnd = win32->GetNativeHandle().mValue;
  const MARGINS margins {-1};
  DwmExtendFrameIntoClientArea(hwnd, &margins);
}

MenuFlyoutResult BeginMenuFlyout(bool* const open, const ID id) {
  FUI_ASSERT(open);
  if (!*open) {
    return false;
  }
  *open = BeginMenuFlyout(id);
  return *open;
}

MenuFlyoutResult BeginAppBarButtonMenuFlyout(
  Widgets::AppBarButton* const button,
  bool* const open,
  const bool wasActivated,
  const ID id) {
  FUI_ASSERT(open);
  if (!*open) {
    ClearCommandBarFlyout(button, false);
    return false;
  }
  *open = BeginMenuFlyoutImpl(id, {}, button, wasActivated, open);
  if (!*open) {
    ClearCommandBarFlyout(button, false);
  }
  return *open;
}

MenuFlyoutSubItemResult BeginMenuFlyoutSubItem(
  const std::string_view glyph,
  const std::string_view label,
  const ID id) {
  const auto item
    = immediate_detail::ChildlessWidget<Widgets::MenuFlyoutSubItem>(id);
  item->SetGlyph(glyph);
  item->SetLabel(label);

  auto* const menu = immediate_detail::GetCurrentParentNode();
  const auto state
    = menu->GetOrCreateContext<GUI_detail::menu_flyout_detail::State>();
  if (item->ConsumeWasActivated()) {
    state->SetActiveSubmenu(item->GetID());
  }
  if (!state->IsActiveSubmenu(item->GetID())) {
    return {item, false};
  }

  const auto popupID = ID {"MenuFlyoutSubItemPopup"}.Mixin(id);
  if (!BeginMenuFlyoutImpl(popupID, Point {item->GetSize().mWidth, 0})) {
    state->CloseSubmenu(item->GetID());
    return {item, false};
  }

  return {item, true};
}

MenuFlyoutItemResult MenuFlyoutItem(
  const std::string_view glyph,
  const std::string_view label,
  const ID id) {
  const auto w = immediate_detail::ChildlessWidget<Widgets::MenuFlyoutItem>(id);
  w->SetGlyph(glyph);
  w->SetLabel(label);
  const auto activated = ConsumeAndCloseMenuFlyoutItem(w);
  return {w, activated};
}

ToggleMenuFlyoutItemResult ToggleMenuFlyoutItem(
  bool* const isChecked,
  const std::string_view label,
  const ID id) {
  const auto w
    = immediate_detail::ChildlessWidget<Widgets::ToggleMenuFlyoutItem>(id);
  auto checked = isChecked && *isChecked;
  const auto activated = ConsumeAndCloseMenuFlyoutItem(w);
  if (activated) {
    checked = !checked;
    if (isChecked) {
      *isChecked = checked;
    }
  }
  w->SetIsChecked(checked);
  w->SetLabel(label);
  return {w, activated};
}

void MenuFlyoutSeparator(const ID id) {
  immediate_detail::ChildlessWidget<Widgets::Widget>(
    id,
    MenuFlyoutSeparatorStyleClass,
    StaticTheme::MenuFlyout::MenuFlyoutSeparatorStyle());
}

}// namespace FredEmmott::GUI::Immediate
