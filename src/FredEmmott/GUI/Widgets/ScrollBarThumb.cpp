// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "ScrollBarThumb.hpp"

#include "FredEmmott/GUI/StaticTheme/ScrollBar.hpp"
#include "FredEmmott/GUI_detail/scroll_bar_detail.hpp"

namespace FredEmmott::GUI::Widgets {
using namespace StaticTheme::ScrollBar;
using namespace FredEmmott::GUI_detail::scroll_bar_detail;

namespace {

constexpr LiteralStyleClass ScrollBarThumbStyleClass("ScrollBar/Thumb");

auto BaseThumbStyle() {
  using namespace PseudoClasses;
  return Style()
    .BackgroundColor(ScrollBarThumbFill)
    .BorderRadius(ScrollBarCornerRadius)
    .And(Disabled, Style().BackgroundColor(ScrollBarThumbFillDisabled))
    .And(Hover, Style().BackgroundColor(ScrollBarThumbFillPointerOver));
}

auto& HorizontalThumbStyle() {
  static const ImmutableStyle ret {
    BaseThumbStyle()
      + Style()
          .MinHeight(ScrollBarHorizontalThumbMinHeight)
          .MinWidth(ScrollBarHorizontalThumbMinWidth),
  };
  return ret;
}

auto& VerticalThumbStyle() {
  static const ImmutableStyle ret {
    BaseThumbStyle()
      + Style()
          .MinHeight(ScrollBarVerticalThumbMinHeight)
          .MinWidth(ScrollBarVerticalThumbMinWidth),
  };
  return ret;
}

}// namespace

ScrollBarThumb::ScrollBarThumb(Window* const window, const Orientation o)
  : Widget(
      window,
      ScrollBarThumbStyleClass,
      (o == Orientation::Horizontal) ? HorizontalThumbStyle()
                                     : VerticalThumbStyle()) {}

ScrollBarThumb::~ScrollBarThumb() = default;

Widget::EventHandlerResult ScrollBarThumb::OnMouseButtonPress(
  const MouseEvent& e) {
  if (this->IsDisabled() || !e.IsValid()) {
    return EventHandlerResult::Default;
  }
  (void)Widget::OnMouseButtonPress(e);

  mDragStart = e.mWindowPoint;
  this->StartMouseCapture();
  return EventHandlerResult::StopPropagation;
}

void ScrollBarThumb::OnDrag(std::function<void(Point*)> callback) {
  mOnDragCallback = std::move(callback);
}
void ScrollBarThumb::OnDrop(std::function<void(Point)> callback) {
  mOnDropCallback = std::move(callback);
}

ScrollBarThumb::EventHandlerResult ScrollBarThumb::OnMouseMove(
  const MouseEvent& e) {
  if (!mDragStart.has_value()) {
    return EventHandlerResult::Default;
  }

  Point delta {e.mWindowPoint - *mDragStart};
  if (mOnDragCallback) {
    mOnDragCallback(&delta);
  }
  *mDragStart += delta;
  return EventHandlerResult::StopPropagation;
}

Widget::EventHandlerResult ScrollBarThumb::OnMouseButtonRelease(
  const MouseEvent& e) {
  if (this->IsDisabled() || !mDragStart.has_value()) {
    return EventHandlerResult::Default;
  }
  std::ignore = Widget::OnMouseButtonRelease(e);

  if (mOnDropCallback) {
    mOnDropCallback(e.mWindowPoint - *mDragStart);
  }

  mDragStart = std::nullopt;
  this->EndMouseCapture();
  return EventHandlerResult::StopPropagation;
}

}// namespace FredEmmott::GUI::Widgets