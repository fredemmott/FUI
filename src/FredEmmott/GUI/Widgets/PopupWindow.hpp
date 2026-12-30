// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Window.hpp>

#include "Widget.hpp"

namespace FredEmmott::GUI::Widgets {

class PopupWindow : public Widget {
 public:
  PopupWindow(Window*, Widget* popupAnchor);
  ~PopupWindow() override;

  [[nodiscard]]
  Window* GetWindow() const noexcept {
    return mWindow.get();
  }
  [[nodiscard]]
  Widget* GetPopupAnchor() const noexcept {
    return mPopupAnchor;
  }
  void SetPopupAnchor(Widget* anchor) noexcept {
    mPopupAnchor = anchor;
  }
  [[nodiscard]]
  static PopupWindow* FindForWindow(Window*) noexcept;
  [[nodiscard]]
  static bool IsOpenForAnchor(const Widget*) noexcept;
  static bool CloseForAnchor(const Widget*);
  std::expected<void, int> BeginFrame();

 protected:
  virtual void BeforeOpen();
  ComputedStyleFlags OnComputedStyleChange(const Style& style, StateFlags state)
    override;
  FrameRateRequirement GetFrameRateRequirement() const noexcept override;

 private:
  friend class ::FredEmmott::GUI::Window;
  static void OnWindowClosing(Window*);

  bool mHasBegunFrame {};
  bool mHasNotifiedClosed {};
  Widget* mPopupAnchor {};
  std::unique_ptr<Widget> mRootWidget;
  std::unique_ptr<Window> mWindow;
};
}// namespace FredEmmott::GUI::Widgets
