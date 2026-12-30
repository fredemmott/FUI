// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "PopupWindow.hpp"

#include <memory>

#include <FredEmmott/GUI/StaticTheme/Common.hpp>
#include <FredEmmott/GUI/Widgets/PopupWindow.hpp>
#include <FredEmmott/GUI_detail/immediate_detail.hpp>

#include "Button.hpp"
#include "FredEmmott/GUI/Windows/Win32Window.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"

namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

struct ParentContext {
  Window* mPreviousWindow {nullptr};
  Window* mWindow {nullptr};
  decltype(tStack) mWindowStack;
  bool mNeedAdditionalFrame {false};
};
thread_local std::vector<ParentContext> tPopupStack;

static void PopParentContext() {
  auto& back = tPopupStack.back();
  tWindow = back.mPreviousWindow;
  tStack = std::move(back.mWindowStack);

  if (back.mNeedAdditionalFrame) {
    tNeedAdditionalFrame = true;
  }

  tPopupStack.pop_back();
}

template <class TPopupWidget>
BasicPopupWindowResult BeginBasicPopupWindowImpl(
  const Point initialPositionOffset,
  const ID id) {
  auto anchor = GetCurrentNode();
  const auto anchorContext
    = anchor
    ? anchor->GetContext<
      ::FredEmmott::GUI_detail::widget_detail::PopupAnchorContext>()
    : nullptr;

  auto* const popupWidget = BeginWidget<TPopupWidget>(id, anchor);
  auto window = popupWidget->GetWindow();
  if (anchor && !window->GetNativeHandle()) {
    bool positioned {false};
    if (anchorContext) {
      if (anchorContext->mNativePosition) {
        window->SetInitialPositionInNativeCoords(
          *anchorContext->mNativePosition);
        anchorContext->mNativePosition.reset();
        positioned = true;
      } else if (anchorContext->mAnchor) {
        anchor = anchorContext->mAnchor;
      }
    }
    if (!positioned) {
      window->SetInitialPositionInNativeCoords(tWindow->CanvasPointToNativePoint(
        anchor->GetTopLeftCanvasPoint() + initialPositionOffset));
    }
  }
  popupWidget->SetPopupAnchor(anchor);

  tPopupStack.emplace_back(
    tWindow, window, std::move(tStack), tNeedAdditionalFrame);
  tWindow = nullptr;
  tStack = {};

  // TODO: mark as closed, handle re-open
  if (popupWidget->BeginFrame()) {
    return true;
  }

  window->Close();
  PopParentContext();
  EndWidget<Widgets::PopupWindow>();
  tStack.back().mNewSiblings.pop_back();
  return false;
}

void BasicPopupWindowResultMixin::MakeModal(const bool modal) {
  static_cast<Win32Window*>(tWindow)->SetIsModal(modal);
}

}// namespace FredEmmott::GUI_detail::immediate_detail

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;
using Widgets::PopupWindow;
using namespace immediate_detail;

BasicPopupWindowResult BeginBasicPopupWindow(const ID id) {
  return BeginBasicPopupWindow(Point{}, id);
}

BasicPopupWindowResult BeginBasicPopupWindow(
  const Point initialPositionOffset,
  const ID id) {
  return BeginBasicPopupWindowImpl<PopupWindow>(initialPositionOffset, id);
}

BasicPopupWindowResult BeginBasicPopupWindow(bool* open, ID id) {
  FUI_ASSERT(open);
  if (!*open) {
    return false;
  }

  *open = BeginBasicPopupWindow(id);
  return *open;
}

void ClosePopupWindow() {
  if (!tPopupStack.empty()) {
    tPopupStack.back().mWindow->Close();
    return;
  }
  tWindow->Close();
}

void EndBasicPopupWindow() {
  auto window = tPopupStack.back().mWindow;
  window->EndFrame();
  PopParentContext();
  EndWidget<PopupWindow>();
}

void EndPopup() {
  EndWidget<Widget>();
  EndBasicPopupWindow();
}

PopupResult BeginPopup(const ID id) {
  if (!BeginBasicPopupWindow(id)) {
    return false;
  }

  using namespace StaticTheme::Common;
  static const ImmutableStyle PopupStyles {
    Style()
      .BackgroundColor(AcrylicBackgroundFillColorDefaultBrush)
      .BorderColor(SurfaceStrokeColorDefaultBrush)
      .BorderRadius(OverlayCornerRadius)
      .BorderWidth(2)
      .Padding(20),
  };

  BeginWidget<Widget>(
    ID {0}, LiteralStyleClass {"PopupWindow/Anchor"}, PopupStyles);

  return {true};
}

PopupResult BeginPopup(bool* open, ID id) {
  if (!(open && *open)) {
    return false;
  }
  *open = BeginPopup(id);
  return *open;
}

}// namespace FredEmmott::GUI::Immediate