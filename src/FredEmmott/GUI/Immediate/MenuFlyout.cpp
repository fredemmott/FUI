// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "MenuFlyout.hpp"

#include <algorithm>
#include <vector>

#include "FredEmmott/GUI/StaticTheme/MenuFlyout.hpp"
#include "FredEmmott/GUI/Widgets/MenuFlyoutItem.hpp"
#include "FredEmmott/GUI/Widgets/MenuFlyoutSubItem.hpp"
#include "FredEmmott/GUI/Widgets/PopupWindow.hpp"
#include "FredEmmott/GUI/Widgets/ToggleMenuFlyoutItem.hpp"
#include "FredEmmott/GUI/Windows/Win32Window.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"
#include "FredEmmott/GUI_detail/widget_detail.hpp"
#include "PopupWindow.hpp"

namespace FredEmmott::GUI::Immediate {

namespace {

constexpr LiteralStyleClass MenuFlyoutStyleClass {"MenuFlyout"};
constexpr LiteralStyleClass MenuFlyoutSeparatorStyleClass {
  "MenuFlyout/Separator"};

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

bool BeginMenuFlyoutImpl(const ID id, const Point initialPositionOffset) {
  auto* const anchor = immediate_detail::GetCurrentNode();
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
