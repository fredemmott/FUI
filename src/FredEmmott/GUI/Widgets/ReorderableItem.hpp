// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Widgets/Widget.hpp>
#include <chrono>
#include <vector>

namespace FredEmmott::GUI::Widgets {
class ReorderableItem;
}

namespace FredEmmott::GUI_detail::widget_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Widgets;
template <class TOnReorder>
bool ReorderItems(
  Widget*,
  std::vector<Widget*>,
  ReorderableItem*,
  float,
  float,
  TOnReorder&&);
}

namespace FredEmmott::GUI::Widgets {
class ReorderableItem : public Widget {
 public:
  explicit ReorderableItem(
    Window*,
    StyleClass,
    const ImmutableStyle&,
    bool consumeReleaseWithoutReordering = false,
    const StyleClasses& = {});
  ~ReorderableItem() override;

 protected:
  virtual bool CanReorder() const noexcept = 0;
  virtual bool ReorderAtPointer(float pointerY, float pointerOffsetY) = 0;
  void CancelDrag();

  void Tick(const std::chrono::steady_clock::time_point& now) override;
  FrameRateRequirement GetFrameRateRequirement() const noexcept override;
  EventHandlerResult OnMouseButtonPress(const MouseEvent&) override;
  EventHandlerResult OnMouseMove(const MouseEvent&) override;
  EventHandlerResult OnMouseButtonRelease(const MouseEvent&) override;

 private:
  template <class TOnReorder>
  friend bool GUI_detail::widget_detail::ReorderItems(
    Widget*,
    std::vector<Widget*>,
    ReorderableItem*,
    float,
    float,
    TOnReorder&&);

  void AnimateShift(float offset);
  void SetDragOffset(float offset);
  void FinishDrag();

  float mDragPointerOffsetY {};
  float mDragOffsetY {};
  float mShiftStartOffsetY {};
  std::chrono::steady_clock::time_point mShiftStartedAt {};
  bool mIsDragging {};
  bool mIsShiftAnimating {};
  bool mHasReordered {};
  bool mConsumeReleaseWithoutReordering {};
};

}// namespace FredEmmott::GUI::Widgets
