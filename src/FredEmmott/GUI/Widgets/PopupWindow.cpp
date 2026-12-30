// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "PopupWindow.hpp"

#include <unordered_map>
#include <vector>

#include "IPopupAnchor.hpp"
#include "WidgetList.hpp"

namespace FredEmmott::GUI::Widgets {

namespace {

thread_local std::unordered_map<Window*, PopupWindow*> tPopupWindows;

}// namespace

namespace {

const auto& InvisibleStyle() {
  static const ImmutableStyle ret {
    Style().Display(Display::None),
  };
  return ret;
}

}// namespace

PopupWindow::PopupWindow(
  Window* const window,
  Widget* const popupAnchor)
  : Widget(
      window,
      LiteralStyleClass {"PopupWindow"},
      InvisibleStyle(),
      {PseudoClasses::LayoutOrphan}),
    mPopupAnchor(popupAnchor),
    mWindow(window->CreatePopup()) {
  tPopupWindows.emplace(mWindow.get(), this);
  mWindow->SetParent(window);
}

PopupWindow::~PopupWindow() {
  tPopupWindows.erase(mWindow.get());
}

PopupWindow* PopupWindow::FindForWindow(Window* const window) noexcept {
  const auto it = tPopupWindows.find(window);
  return it == tPopupWindows.end() ? nullptr : it->second;
}

bool PopupWindow::IsOpenForAnchor(const Widget* const anchor) noexcept {
  if (!anchor) {
    return false;
  }
  for (const auto& entry: tPopupWindows) {
    const auto popup = entry.second;
    if (popup->GetPopupAnchor() == anchor && !popup->mHasNotifiedClosed) {
      return true;
    }
  }
  return false;
}

void PopupWindow::OnWindowClosing(Window* const window) {
  auto* const popup = FindForWindow(window);
  if (!popup || popup->mHasNotifiedClosed) {
    return;
  }

  popup->mHasNotifiedClosed = true;
  if (auto* const anchor = dynamic_cast<IPopupAnchor*>(popup->mPopupAnchor)) {
    anchor->OnPopupClosed();
  }
}

bool PopupWindow::CloseForAnchor(const Widget* const anchor) {
  if (!anchor) {
    return false;
  }

  std::vector<Window*> windows;
  for (const auto& [window, popup]: tPopupWindows) {
    if (popup->GetPopupAnchor() == anchor) {
      windows.push_back(window);
    }
  }
  for (auto* const window: windows) {
    window->Close();
  }
  return !windows.empty();
}

std::expected<void, int> PopupWindow::BeginFrame() {
  if (!mHasBegunFrame) {
    BeforeOpen();
    mHasBegunFrame = true;
  }
  return mWindow->BeginFrame();
}

void PopupWindow::BeforeOpen() {}

Widget::ComputedStyleFlags PopupWindow::OnComputedStyleChange(
  const Style& style,
  const StateFlags flags) {
  auto ret = Widget::OnComputedStyleChange(style, flags);
  if (mWindow->GetFrameRateRequirement().RequiresSmoothAnimation()) {
    ret |= ComputedStyleFlags::Animating;
  }
  return ret;
}
FrameRateRequirement PopupWindow::GetFrameRateRequirement() const noexcept {
  return Widget::GetFrameRateRequirement() + mWindow->GetFrameRateRequirement();
}

}// namespace FredEmmott::GUI::Widgets