// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "MenuFlyoutItem.hpp"

#include <utility>

#include "FredEmmott/GUI/Window.hpp"
#include "FredEmmott/GUI/StaticTheme/MenuFlyout.hpp"
#include "FredEmmott/GUI/StaticTheme/MenuFlyout.handwritten.hpp"
#include "Label.hpp"
#include "MenuFlyout.hpp"

namespace FredEmmott::GUI::Widgets {

namespace {
constexpr LiteralStyleClass MenuFlyoutItemStyleClass {"MenuFlyoutItem"};
constexpr LiteralStyleClass MenuFlyoutItemLabelStyleClass {
  "MenuFlyoutItem/Label"};

constexpr auto GlyphSize = StaticTheme::MenuFlyout::MenuFlyoutIconSize;

const ImmutableStyle& MenuFlyoutItemLabelStyle() {
  static const ImmutableStyle ret {
    Style().Margin(
      StaticTheme::MenuFlyout::MenuFlyoutItemPlaceholderThemeThickness),
  };
  return ret;
}

}// namespace

MenuFlyoutItem::MenuFlyoutItem(Window* const window)
  : MenuFlyoutItem(window, StaticTheme::MenuFlyout::MenuFlyoutItemStyle()) {}

MenuFlyoutItem::MenuFlyoutItem(
  Window* const window,
  const ImmutableStyle& style,
  const StyleClasses& classes)
  : ButtonBase(window, MenuFlyoutItemStyleClass, style, classes),
    ISelectionItem(this),
    mGlyphFont(SystemFont::ResolveGlyphFont(GlyphSize)),
    mLabel(new Label(
      window,
      MenuFlyoutItemLabelStyleClass,
      MenuFlyoutItemLabelStyle())) {
  this->SetStructuralChildren({mLabel});

  using namespace StaticTheme::MenuFlyout;
  const auto metrics = mGlyphFont.GetMetrics();

  mGlyphOffset = {
    (-mGlyphFont.MeasureTextWidth(mGlyph) / 2)
      + MenuFlyoutItemThemePadding.GetLeft() + MenuFlyoutItemBorderThickness,
    (metrics.mDescent - metrics.mAscent) / 2
      + MenuFlyoutItemThemePadding.GetTop() + MenuFlyoutItemBorderThickness,
  };
}

MenuFlyoutItem::~MenuFlyoutItem() = default;

void MenuFlyoutItem::Select() {
  for (const auto sibling: GetSelectionContainer()->GetSelectionItems()) {
    if (sibling != this) {
      if (const auto item = dynamic_cast<MenuFlyoutItem*>(sibling->GetWidget())) {
        item->mIsSelected = false;
      }
    }
  }
  mIsSelected = true;
  MarkSelected();
}

ISelectionContainer* MenuFlyoutItem::GetSelectionContainer() const noexcept {
  auto parent = GetLogicalParentOrNull();
  while (parent) {
    if (const auto menu = dynamic_cast<MenuFlyout*>(parent)) {
      return menu;
    }
    parent = parent->GetLogicalParentOrNull();
  }
  FUI_ASSERT(false, "MenuFlyoutItem does not belong to a MenuFlyout");
  return nullptr;
}

void MenuFlyoutItem::SetIsHiddenBySelection(const bool value) {
  this->ToggleStyleClass(
    StaticTheme::MenuFlyout::MenuFlyoutItemHiddenBySelectionStyleClass, value);
}

void MenuFlyoutItem::SetGlyph(const std::string_view glyph) {
  mGlyph = glyph;
}

void MenuFlyoutItem::SetLabel(const std::string_view label) {
  mLabel->SetText(label);
}

bool MenuFlyoutItem::HasGlyph() const noexcept {
  return !GetDisplayGlyph().empty();
}

void MenuFlyoutItem::SetGlyphColumnVisible(const bool visible) {
  mLabel->SetMutableStyles(
    Style().Margin(
      visible ? StaticTheme::MenuFlyout::MenuFlyoutItemPlaceholderThemeThickness
              : 0.f));
}

void MenuFlyoutItem::PaintOwnContent(
  Renderer* renderer,
  const Rect& rect,
  const Style& style) const {
  ButtonBase::PaintOwnContent(renderer, rect, style);

  if (!IsGlyphVisible() || GetDisplayGlyph().empty()) {
    return;
  }

  const auto glyphPos = rect.GetTopLeft() + mGlyphOffset
    + Point {
      0,
      (rect.GetHeight() - mGlyphFont.GetMetrics().mSize) / 2,
    };
  renderer->DrawText(
    *style.Color(), rect, mGlyphFont, GetDisplayGlyph(), glyphPos);
}

std::string_view MenuFlyoutItem::GetDisplayGlyph() const noexcept {
  return mGlyph;
}

}// namespace FredEmmott::GUI::Widgets