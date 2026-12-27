// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "CommandBar.hpp"

#include <FredEmmott/GUI/Immediate/AppBarButton.hpp>
#include <FredEmmott/GUI/Immediate/AppBarSeparator.hpp>
#include <FredEmmott/GUI/Immediate/AppBarToggleButton.hpp>
#include <FredEmmott/GUI/Immediate/MenuFlyout.hpp>
#include <FredEmmott/GUI/Immediate/PopupWindow.hpp>
#include <FredEmmott/GUI/StaticTheme/CommandBar.hpp>
#include <FredEmmott/GUI/StaticTheme/Generic.hpp>
#include <FredEmmott/GUI/Widgets/AppBarButton.hpp>
#include <FredEmmott/GUI/Widgets/AppBarSeparator.hpp>
#include <FredEmmott/GUI/Widgets/AppBarToggleButton.hpp>
#include <FredEmmott/GUI/Widgets/MenuFlyoutItem.hpp>
#include <FredEmmott/GUI/Widgets/MenuFlyoutSubItem.hpp>
#include <FredEmmott/GUI/Widgets/PopupWindow.hpp>
#include <FredEmmott/GUI/Widgets/ToggleMenuFlyoutItem.hpp>
#include <FredEmmott/GUI/assert.hpp>
#include <FredEmmott/GUI_detail/widget_detail/CommandBarContext.hpp>
#include <FredEmmott/GUI_detail/widget_detail.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <unordered_set>
#include <vector>

namespace FredEmmott::GUI::Immediate {

namespace {

enum class CommandKind : uint8_t {
  Button,
  ToggleButton,
};

constexpr float AppBarButtonWidth {68};
constexpr float CommandBarOverflowButtonWidth {
  StaticTheme::Generic::AppBarExpandButtonThemeWidth};
constexpr LiteralStyleClass CommandBarSecondaryItemsRootStyleClass {
  "CommandBar/SecondaryItems"};

const ImmutableStyle& CommandBarSecondaryItemsRootStyle() {
  static const ImmutableStyle ret {Style().Display(Display::None)};
  return ret;
}

struct CommandEntry {
  CommandKind mKind {CommandKind::Button};
  Widgets::Widget* mWidget {nullptr};
};

struct CommandGroup {
  std::vector<CommandEntry> mCommands;
  Widgets::Widget* mSeparatorBefore {nullptr};
};

void AppendFlattenedChildren(
  std::vector<Widgets::Widget*>& out,
  const std::vector<Widgets::Widget*>& in) {
  for (auto&& it: in) {
    if (!dynamic_cast<Widgets::widget_detail::IMetaContainer*>(it)) {
      out.push_back(it);
      continue;
    }
    AppendFlattenedChildren(out, it->GetLogicalChildren());
  }
}

void AppendSelectedChildren(
  std::vector<Widgets::Widget*>& out,
  Widgets::Widget* const widget,
  std::unordered_set<Widgets::Widget*>& retained,
  Widgets::Widget* const secondaryItemsRoot) {
  if (widget == secondaryItemsRoot || retained.contains(widget)) {
    out.push_back(widget);
    return;
  }
  if (dynamic_cast<Widgets::PopupWindow*>(widget)) {
    retained.insert(widget);
    out.push_back(widget);
    return;
  }
  if (!dynamic_cast<Widgets::widget_detail::IMetaContainer*>(widget)) {
    return;
  }

  const auto children = widget->GetLogicalChildren();
  std::vector<Widgets::Widget*> selectedChildren;
  selectedChildren.reserve(children.size());
  for (auto* const child: children) {
    AppendSelectedChildren(
      selectedChildren, child, retained, secondaryItemsRoot);
  }
  if (selectedChildren.empty()) {
    return;
  }
  if (selectedChildren != children) {
    widget->SetLogicalChildren(selectedChildren);
  }
  retained.insert(widget);
  out.push_back(widget);
}

ID MakeInternalID(const ID scope, const std::string_view name) {
  return ID {"CommandBar"}.Mixin(scope).Mixin(ID {name});
}

std::vector<CommandGroup> MakeGroups(
  const std::vector<Widgets::Widget*>& children) {
  std::vector<CommandGroup> groups;
  CommandGroup current;
  Widgets::Widget* pendingSeparator {nullptr};

  std::vector<Widgets::Widget*> flattened;
  flattened.reserve(children.size());
  AppendFlattenedChildren(flattened, children);

  for (auto* const widget: flattened) {
    if (dynamic_cast<Widgets::PopupWindow*>(widget)) {
      continue;
    }
    if (dynamic_cast<Widgets::AppBarSeparator*>(widget)) {
      if (!current.mCommands.empty()) {
        groups.emplace_back(std::move(current));
        current = {};
        pendingSeparator = widget;
      } else if (!groups.empty() && !pendingSeparator) {
        pendingSeparator = widget;
      }
      continue;
    }

    CommandKind kind;
    if (dynamic_cast<Widgets::AppBarToggleButton*>(widget)) {
      kind = CommandKind::ToggleButton;
    } else if (dynamic_cast<Widgets::AppBarButton*>(widget)) {
      kind = CommandKind::Button;
    } else {
      FUI_ASSERT(
        false,
        "CommandBar children must be AppBarButtons, AppBarToggleButtons, or "
        "AppBarSeparators");
      continue;
    }

    if (current.mCommands.empty() && !groups.empty()) {
      current.mSeparatorBefore = pendingSeparator;
      pendingSeparator = nullptr;
    }
    current.mCommands.push_back({kind, widget});
  }

  if (!current.mCommands.empty()) {
    groups.emplace_back(std::move(current));
  }
  return groups;
}

float MeasurePrimaryWidget(const Widgets::Widget* widget) {
  const auto button = dynamic_cast<const Widgets::AppBarButton*>(widget);
  if (
    const auto width = widget->GetSize().mWidth;
    std::isfinite(width) && width > 1) {
    return width;
  }
  if (button) {
    return AppBarButtonWidth;
  }

  return dynamic_cast<const Widgets::AppBarSeparator*>(widget) ? 1 : 68;
}

bool IsDirectlyOrAncestorDisabled(const Widgets::Widget* widget) {
  while (widget) {
    if (widget->IsDirectlyDisabled()) {
      return true;
    }
    widget = widget->GetLogicalParentOrNull();
  }
  return false;
}

float MeasureGroup(const CommandGroup& group, const bool includeSeparator) {
  auto width = 0.0f;
  if (includeSeparator && group.mSeparatorBefore) {
    width += MeasurePrimaryWidget(group.mSeparatorBefore) + 16;
  }
  for (const auto command: group.mCommands) {
    width += MeasurePrimaryWidget(command.mWidget);
  }
  return width;
}

float GetAvailableWidth(const Widgets::CommandBar* widget) {
  auto width = widget->GetSize().mWidth;
  if ((!std::isfinite(width) || width <= 0)) {
    if (const auto parent = widget->GetStructuralParentOrNull()) {
      width = parent->GetSize().mWidth;
    }
  }
  if (!std::isfinite(width) || width <= 0) {
    width = std::numeric_limits<float>::infinity();
  }

  const auto maxWidth = widget->GetMaxWidthOverride();
  if (maxWidth.has_value()) {
    width = std::min(width, maxWidth.value());
  }

  return width;
}

std::size_t SelectPrimaryGroupCount(
  const std::vector<CommandGroup>& groups,
  const float availableWidth,
  const float overflowButtonWidth,
  const bool forceOverflow) {
  auto totalWidth = 0.0f;
  for (std::size_t i = 0; i < groups.size(); ++i) {
    totalWidth += MeasureGroup(groups[i], i > 0);
  }
  if (!forceOverflow && totalWidth <= availableWidth) {
    return groups.size();
  }

  const auto primaryWidth
    = std::max(0.0f, availableWidth - overflowButtonWidth);
  auto usedWidth = 0.0f;
  std::size_t count {0};
  for (std::size_t i = 0; i < groups.size(); ++i) {
    const auto groupWidth = MeasureGroup(groups[i], i > 0);
    if (usedWidth + groupWidth > primaryWidth) {
      break;
    }
    usedWidth += groupWidth;
    ++count;
  }
  return count;
}

bool HasOpenCommandBar() {
  const auto& stack = immediate_detail::tStack;
  for (std::size_t i = 0; i + 1 < stack.size(); ++i) {
    const auto& siblings = stack[i].mNewSiblings;
    if (
      !siblings.empty()
      && dynamic_cast<Widgets::CommandBar*>(siblings.back())) {
      return true;
    }
  }
  return false;
}

Widgets::Widget* AddOverflowCommand(
  const CommandEntry& entry,
  GUI_detail::widget_detail::CommandBarContext& context,
  const ID overflowID) {
  const auto button = dynamic_cast<Widgets::AppBarButton*>(entry.mWidget);
  if (entry.mKind == CommandKind::Button) {
    auto* const item = button->HasFlyout()
      ? static_cast<Widgets::MenuFlyoutItem*>(
          immediate_detail::ChildlessWidget<Widgets::MenuFlyoutSubItem>(
            overflowID))
      : immediate_detail::ChildlessWidget<Widgets::MenuFlyoutItem>(
          overflowID);
    item->SetGlyph(button->GetGlyph());
    item->SetLabel(button->GetLabel());
    item->SetIsDirectlyDisabled(IsDirectlyOrAncestorDisabled(entry.mWidget));
    if (button->HasFlyout()) {
      button
        ->GetOrCreateContext<Widgets::widget_detail::PopupAnchorContext>(
          nullptr)
        ->mCloseRequests = context.mPopupCloseRequests;
    }
    return item;
  }

  const auto toggle = dynamic_cast<Widgets::AppBarToggleButton*>(entry.mWidget);
  auto isOn = toggle->IsOn();
  const auto item = ToggleMenuFlyoutItem(
    &isOn, button->GetLabel(), overflowID);
  immediate_detail::widget_from_result<Widgets::ToggleMenuFlyoutItem>(item)
    ->SetIsDirectlyDisabled(IsDirectlyOrAncestorDisabled(entry.mWidget));
  if (item.GetValue()) {
    context.mOverflowToggleStates.insert_or_assign(
      GUI_detail::widget_detail::GetCommandBarCommandID(
        entry.mWidget, context.mWidget),
      isOn);
    context.mOverflowOpen = false;
  }
  return nullptr;
}

}// namespace

CommandBarResult BeginCommandBar(const ID id) {
  FUI_ASSERT(!HasOpenCommandBar(), "CommandBars can not be nested");
  auto* const widget = immediate_detail::BeginWidget<Widgets::CommandBar>(id);
  auto* const context
    = widget->GetOrCreateContext<GUI_detail::widget_detail::CommandBarContext>();
  context->mWidget = widget;
  context->mID = id;
  context->mSecondaryItemsRoot = nullptr;
  context->mPopupCloseRequests->mCloseAttachedPopupRequested = false;
  context->mOverflowActivations.clear();
  for (const auto& entry: context->mOverflowWidgets) {
    const auto& overflowWidget = entry.second;
    if (
      const auto item
      = dynamic_cast<Widgets::MenuFlyoutItem*>(overflowWidget.mWidget);
      item && item->ConsumeWasActivated()) {
      auto& activation
        = context->mOverflowActivations[overflowWidget.mCommandID];
      if (dynamic_cast<Widgets::MenuFlyoutSubItem*>(item)) {
        const auto topRight
          = item->GetTopLeftCanvasPoint() + Point {item->GetSize().mWidth, 0};
        activation = item->GetOwnerWindow()->CanvasPointToNativePoint(topRight);
      }
    }
  }
  context->mOverflowWidgets.clear();
  return {widget};
}

CommandBarSecondaryItemsResult BeginCommandBarSecondaryItems() {
  const auto commandBar
    = immediate_detail::GetCurrentParentNode<Widgets::CommandBar>();
  FUI_ASSERT(
    commandBar, "BeginCommandBarSecondaryItems requires an open CommandBar");
  auto* const secondaryItemsRoot
    = immediate_detail::ChildlessWidget<Widgets::Widget>(
      MakeInternalID(ID {commandBar->GetID()}, "secondary-items"),
      CommandBarSecondaryItemsRootStyleClass,
      CommandBarSecondaryItemsRootStyle());
  commandBar->GetContext<GUI_detail::widget_detail::CommandBarContext>()
    ->mSecondaryItemsRoot = secondaryItemsRoot;
  immediate_detail::PushParentOverride(secondaryItemsRoot);
  return {};
}

void EndCommandBarSecondaryItems() {
  immediate_detail::PopParentOverride();
}

void EndCommandBar() {
  auto* const widget
    = immediate_detail::GetCurrentParentNode<Widgets::CommandBar>();
  FUI_ASSERT(widget, "EndCommandBar without BeginCommandBar");
  auto* const context
    = widget->GetContext<GUI_detail::widget_detail::CommandBarContext>();
  FUI_ASSERT(context, "CommandBar context is missing");
  auto& frame = immediate_detail::tStack.back();
  const auto declaredChildren = frame.mNewSiblings;
  context->mOverflowToggleStates.clear();
  Widgets::Widget* secondaryItemsRoot {nullptr};
  std::vector<Widgets::Widget*> flattenedDeclaredChildren;
  flattenedDeclaredChildren.reserve(declaredChildren.size());
  AppendFlattenedChildren(flattenedDeclaredChildren, declaredChildren);
  std::vector<Widgets::Widget*> primaryDeclaredChildren;
  primaryDeclaredChildren.reserve(flattenedDeclaredChildren.size());
  for (auto* const child: flattenedDeclaredChildren) {
    if (child == context->mSecondaryItemsRoot) {
      secondaryItemsRoot = child;
    } else {
      primaryDeclaredChildren.push_back(child);
    }
  }
  auto groups = MakeGroups(primaryDeclaredChildren);
  const auto secondaryGroups = secondaryItemsRoot
    ? MakeGroups(secondaryItemsRoot->GetLogicalChildren())
    : std::vector<CommandGroup> {};
  auto primaryGroupCount = SelectPrimaryGroupCount(
    groups,
    GetAvailableWidth(context->mWidget),
    CommandBarOverflowButtonWidth,
    !secondaryGroups.empty());
  const bool hasOverflow
    = primaryGroupCount < groups.size() || !secondaryGroups.empty();
  if (primaryGroupCount < groups.size()) {
    groups[primaryGroupCount].mSeparatorBefore = nullptr;
  }

  context->mOverflowOpen &= hasOverflow;
  Widgets::AppBarButton* overflowButton {nullptr};
  if (hasOverflow) {
    overflowButton = immediate_detail::ChildlessWidget<Widgets::AppBarButton>(
      MakeInternalID(context->mID, "overflow-button"));
    overflowButton->SetGlyph("\ue712");
    overflowButton->SetLabel({});
    overflowButton->SetMutableStyles(
      Style().Width(CommandBarOverflowButtonWidth));
    overflowButton->SetHasFlyout(true);
    if (overflowButton->ConsumeWasActivated()) {
      context->mOverflowOpen = !context->mOverflowOpen;
    }
    overflowButton->SetIsFlyoutOpen(context->mOverflowOpen);
  }
  context->mWidget->SetIsOverflowOpen(context->mOverflowOpen);

  bool popupWasBuilt {false};
  if (hasOverflow && context->mOverflowOpen) {
    const auto popupId = MakeInternalID(context->mID, "overflow-popup");
    overflowButton
      ->GetOrCreateContext<Widgets::widget_detail::PopupAnchorContext>(nullptr)
      ->mCloseRequests = context->mPopupCloseRequests;
    if (
      const auto popup
      = BeginMenuFlyout(&context->mOverflowOpen, popupId).Scoped()) {
      popupWasBuilt = true;
      bool overflowHasCommands {false};
      auto* const popupRoot
        = immediate_detail::GetCurrentParentNode<Widgets::Widget>();
      popupRoot->SetMutableStyles(
        Style()
          .BackgroundColor(
            StaticTheme::CommandBar::CommandBarOverflowPresenterBackground)
          .BorderColor(
            StaticTheme::CommandBar::CommandBarOverflowPresenterBorderBrush)
          .BorderWidth(
            StaticTheme::CommandBar::CommandBarOverflowPresenterBorderThickness)
          .MaxWidth(StaticTheme::CommandBar::CommandBarOverflowMaxWidth)
          .Padding(
            StaticTheme::CommandBar::CommandBarOverflowPresenterBorderPadding));

      std::size_t overflowEntryIndex {};
      const auto makeOverflowEntryID = [&] {
        return MakeInternalID(
          context->mID,
          "overflow-entry")
          .Mixin(ID {overflowEntryIndex++});
      };
      const auto addOverflowSeparator = [&] {
        MenuFlyoutSeparator(makeOverflowEntryID());
      };
      const auto addOverflowCommand = [&](const CommandEntry& command) {
        const auto overflowID = makeOverflowEntryID();
        if (
          auto* const overflowWidget
          = AddOverflowCommand(command, *context, overflowID)) {
          context->mOverflowWidgets.emplace(
            overflowWidget->GetID(),
            GUI_detail::widget_detail::CommandBarContext::OverflowWidget {
              .mWidget = overflowWidget,
            .mCommandID = GUI_detail::widget_detail::GetCommandBarCommandID(
                command.mWidget, context->mWidget),
            });
        }
      };

      for (std::size_t i = primaryGroupCount; i < groups.size(); ++i) {
        if (overflowHasCommands && groups[i].mSeparatorBefore) {
          addOverflowSeparator();
        }
        for (const auto& command: groups[i].mCommands) {
          addOverflowCommand(command);
          overflowHasCommands = true;
        }
      }

      if (!secondaryGroups.empty()) {
        if (overflowHasCommands) {
          addOverflowSeparator();
        }
        for (std::size_t i = 0; i < secondaryGroups.size(); ++i) {
          if (i > 0 && secondaryGroups[i].mSeparatorBefore) {
            addOverflowSeparator();
          }
          for (const auto& command: secondaryGroups[i].mCommands) {
            addOverflowCommand(command);
            overflowHasCommands = true;
          }
        }
      }

      if (context->mPopupCloseRequests->mCloseParentPopupRequested) {
        immediate_detail::CloseMenuFlyoutSubmenus(context->mWidget);
        context->mOverflowOpen = false;
      }
      overflowButton->SetIsFlyoutOpen(context->mOverflowOpen);
    }
  }
  context->mPopupCloseRequests->mCloseParentPopupRequested = false;
  context->mWidget->SetIsOverflowOpen(context->mOverflowOpen);
  if (overflowButton) {
    const auto overflowButtonLabelPosition
      = widget->GetLabelPosition() == LabelPosition::Right
      ? LabelPosition::Collapsed
      : widget->GetLabelPosition();
    overflowButton->SetLabelPosition(
      overflowButtonLabelPosition, context->mOverflowOpen);
  }
  const auto setLabelPositionForGroups = [widget, context](const auto& groups) {
    for (const auto& group: groups) {
      for (const auto& command: group.mCommands) {
        if (
          const auto button
          = dynamic_cast<Widgets::AppBarButton*>(command.mWidget)) {
          button->SetLabelPosition(
            widget->GetLabelPosition(), context->mOverflowOpen);
        }
      }
    }
  };
  setLabelPositionForGroups(groups);
  setLabelPositionForGroups(secondaryGroups);

  std::unordered_set<Widgets::Widget*> retainedChildren;
  for (std::size_t i = 0; i < primaryGroupCount; ++i) {
    if (i > 0 && groups[i].mSeparatorBefore) {
      retainedChildren.insert(groups[i].mSeparatorBefore);
    }
    for (const auto& command: groups[i].mCommands) {
      retainedChildren.insert(command.mWidget);
    }
  }
  if (secondaryItemsRoot) {
    retainedChildren.insert(secondaryItemsRoot);
  }

  Widgets::Widget* popupWidget {nullptr};
  if (popupWasBuilt) {
    const auto popupId = MakeInternalID(context->mID, "overflow-popup");
    const auto popup = std::ranges::find(
      frame.mNewSiblings, popupId.GetValue(), &Widgets::Widget::GetID);
    if (popup != frame.mNewSiblings.end()) {
      popupWidget = *popup;
    }
  }

  std::vector<Widgets::Widget*> primaryChildren;
  for (auto* const child: declaredChildren) {
    if (child != secondaryItemsRoot) {
      AppendSelectedChildren(
        primaryChildren, child, retainedChildren, secondaryItemsRoot);
    }
  }
  if (overflowButton) {
    primaryChildren.push_back(overflowButton);
  }
  if (popupWidget) {
    primaryChildren.push_back(popupWidget);
  }
  if (
    secondaryItemsRoot
    && std::ranges::find(declaredChildren, secondaryItemsRoot)
      != declaredChildren.end()) {
    primaryChildren.push_back(secondaryItemsRoot);
  }

  for (auto* const child: declaredChildren) {
    if (!retainedChildren.contains(child)) {
      if (!child->GetStructuralParentOrNull()) {
        delete child;
      }
    }
  }

  context->mOverflowActivations.clear();
  if (!context->mOverflowOpen) {
    context->mOverflowWidgets.clear();
  }
  frame.mNewSiblings = std::move(primaryChildren);
  immediate_detail::EndWidget<Widgets::CommandBar>();
}

}// namespace FredEmmott::GUI::Immediate
