// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "ButtonBase.hpp"
#include "Focusable.hpp"

namespace FredEmmott::GUI::Widgets {

class Label;

class MenuFlyoutItem : public ButtonBase, public ISelectionItem {
 public:
  explicit MenuFlyoutItem(Window*);
  ~MenuFlyoutItem() override;

  void SetGlyph(std::string_view);
  void SetLabel(std::string_view);
  [[nodiscard]]
  bool IsSelected() const noexcept override {
    return mIsSelected;
  }
  void Select() override;
  [[nodiscard]]
  ISelectionContainer* GetSelectionContainer() const noexcept override;
  [[nodiscard]]
  bool HasGlyph() const noexcept;
  void SetGlyphColumnVisible(bool);
  void SetIsHiddenBySelection(bool);

 protected:
  MenuFlyoutItem(Window*, const ImmutableStyle&, const StyleClasses& = {});
  void PaintOwnContent(Renderer*, const Rect&, const Style&) const override;

  [[nodiscard]] virtual bool IsGlyphVisible() const noexcept {
    return !mGlyph.empty();
  }

 private:
  [[nodiscard]]
  std::string_view GetDisplayGlyph() const noexcept;

  Font mGlyphFont;
  Font mLabelFont {};
  std::string mGlyph;
  bool mIsSelected {};
  Label* mLabel {};
  Point mGlyphOffset {};
  Point mLabelOffset {};
};

}// namespace FredEmmott::GUI::Widgets