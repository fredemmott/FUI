// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <string>

#include "Button.hpp"
#include "LabelPosition.hpp"

namespace FredEmmott::GUI::Widgets {
class Label;

class AppBarButton : public Button {
 public:
  explicit AppBarButton(Window*);
  ~AppBarButton() override;

  void SetLabel(std::string_view);
  void SetGlyph(std::string_view);
  [[nodiscard]]
  std::string_view GetLabel() const noexcept;
  [[nodiscard]]
  std::string_view GetGlyph() const noexcept;
  void SetLabelPosition(LabelPosition, bool commandBarOpen);
  void SetIsOutline(bool);
  void SetHasFlyout(bool);
  [[nodiscard]]
  bool HasFlyout() const noexcept {
    return mHasFlyout;
  }
  void SetIsFlyoutOpen(bool);

  [[nodiscard]]
  const Widget* GetFocusDelegate() const noexcept override {
    return mBorderContainer;
  }

 protected:
  void SetIsToggleButton();

 private:
  bool mIsOutline {false};
  bool mHasFlyout {false};
  std::string mLabelText;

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