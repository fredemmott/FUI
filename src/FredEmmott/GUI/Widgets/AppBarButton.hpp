// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <string_view>

#include "ButtonBase.hpp"
#include "CommandBarLabelPosition.hpp"

namespace FredEmmott::GUI::Widgets {
class Label;

class AppBarButton : public ButtonBase {
 public:
  explicit AppBarButton(Window*);
  ~AppBarButton() override;

  void SetLabel(std::string_view);
  void SetGlyph(std::string_view);
  [[nodiscard]]
  std::string_view GetLabel() const noexcept;
  [[nodiscard]]
  std::string_view GetGlyph() const noexcept;
  void SetLabelPosition(CommandBarLabelPosition);
  void SetIsOutline(bool);
  void SetCommandBarIsOpen(bool);

  [[nodiscard]]
  const Widget* GetFocusDelegate() const noexcept override {
    return mBorderContainer;
  }

 protected:
  void SetIsToggleButton();
  EventHandlerResult OnClick(const MouseEvent&) override;

 private:
  bool mIsOutline {false};

  /* To reproduce WinUI3 accurately, we annoyingly have 3 layers of containers:
   * - this widget (hit-test target for clicks)
   *   - border container: actually has the border, but has its own margins
   *     within this container
   *     - content container
   *       - glyph
   *       - label
   */
  Widget* mBorderContainer {};
  Widget* mContentContainer {};
  Label* mGlyph {};
  Label* mLabel {};
};

}// namespace FredEmmott::GUI::Widgets