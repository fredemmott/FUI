// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "ReorderableItem.hpp"

#include <algorithm>
#include <utility>

namespace FredEmmott::GUI::Widgets {
namespace {

constexpr auto ShiftAnimationDuration = std::chrono::milliseconds(180);

}// namespace

ReorderableItem::ReorderableItem(
  Window* const window,
  const StyleClass styleClass,
  const ImmutableStyle& style,
  const bool consumeReleaseWithoutReordering,
  const StyleClasses& styleClasses)
  : Widget(window, styleClass, style, styleClasses),
    mConsumeReleaseWithoutReordering(consumeReleaseWithoutReordering) {}

ReorderableItem::~ReorderableItem() = default;

void ReorderableItem::AnimateShift(const float offset) {
  if (mIsDragging) {
    return;
  }
  mShiftStartOffsetY = offset;
  mShiftStartedAt = std::chrono::steady_clock::now();
  mIsShiftAnimating = true;
  this->SetMutableStyles(Style().TranslateY(offset));
}

void ReorderableItem::SetDragOffset(const float offset) {
  mIsShiftAnimating = false;
  mDragOffsetY = offset;
  this->SetMutableStyles(Style().TranslateY(offset).Opacity(0.82f));
}

void ReorderableItem::FinishDrag() {
  mIsDragging = false;
  this->SetMutableStyles(Style().TranslateY(mDragOffsetY).Opacity(1.0f));
  this->AnimateShift(mDragOffsetY);
  mDragOffsetY = 0;
}

void ReorderableItem::CancelDrag() {
  if (!mIsDragging) {
    return;
  }
  this->EndMouseCapture();
  mHasReordered = false;
  this->FinishDrag();
}

void ReorderableItem::Tick(
  const std::chrono::steady_clock::time_point& now) {
  Widget::Tick(now);
  if (!mIsShiftAnimating) {
    return;
  }

  const auto elapsed = now - mShiftStartedAt;
  const auto t = std::clamp(
    std::chrono::duration<float>(elapsed)
      / std::chrono::duration<float>(ShiftAnimationDuration),
    0.0f,
    1.0f);
  const auto inverse = 1.0f - t;
  const auto eased = 1.0f - inverse * inverse * inverse;
  this->SetMutableStyles(
    Style().TranslateY(mShiftStartOffsetY * (1.0f - eased)));
  mIsShiftAnimating = t < 1.0f;
}

FrameRateRequirement ReorderableItem::GetFrameRateRequirement()
  const noexcept {
  if (mIsShiftAnimating) {
    return Widget::GetFrameRateRequirement()
      + FrameRateRequirement::SmoothAnimation {};
  }
  return Widget::GetFrameRateRequirement();
}

Widget::EventHandlerResult ReorderableItem::OnMouseButtonPress(
  const MouseEvent& event) {
  if (
    !this->CanReorder()
    || event.Get<MouseEvent::ButtonPressEvent>().mPressedButtons
      != MouseButton::Left) {
    return Widget::OnMouseButtonPress(event);
  }

  mIsDragging = true;
  mHasReordered = false;
  mDragPointerOffsetY
    = event.mWindowPoint.mY - this->GetTopLeftCanvasPoint().mY;
  this->StartMouseCapture();
  this->SetDragOffset(0);
  return EventHandlerResult::StopPropagation;
}

Widget::EventHandlerResult ReorderableItem::OnMouseMove(
  const MouseEvent& event) {
  if (!mIsDragging) {
    return Widget::OnMouseMove(event);
  }

  mHasReordered = this->ReorderAtPointer(
                    event.mWindowPoint.mY, mDragPointerOffsetY)
    || mHasReordered;
  return EventHandlerResult::StopPropagation;
}

Widget::EventHandlerResult ReorderableItem::OnMouseButtonRelease(
  const MouseEvent& event) {
  if (!mIsDragging) {
    return Widget::OnMouseButtonRelease(event);
  }

  if (
    event.Get<MouseEvent::ButtonReleaseEvent>().mReleasedButtons
    != MouseButton::Left) {
    return EventHandlerResult::StopPropagation;
  }

  this->EndMouseCapture();
  const auto wasReordered = std::exchange(mHasReordered, false);
  this->FinishDrag();
  if (wasReordered || mConsumeReleaseWithoutReordering) {
    return EventHandlerResult::StopPropagation;
  }
  return Widget::OnMouseButtonRelease(event);
}

}// namespace FredEmmott::GUI::Widgets
