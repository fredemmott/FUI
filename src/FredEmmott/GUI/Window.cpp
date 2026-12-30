// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "Window.hpp"

#include <algorithm>
#include <FredEmmott/GUI/StaticTheme/Generic.hpp>
#include <FredEmmott/GUI/Widgets/PopupWindow.hpp>
#include <thread>
#include <utility>

#include "FredEmmott/GUI/events/KeyEvent.hpp"
#include "Immediate/ContentDialog.hpp"
#include "SystemSettings.hpp"
#include "assert.hpp"
#include "FredEmmott/GUI_detail/immediate_detail.hpp"

namespace FredEmmott::GUI::StaticTheme {
namespace static_theme_detail = ::FredEmmott::GUI_detail::static_theme_detail;
}

namespace FredEmmott::GUI {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;

Window::Window(
  Widgets::Widget* actualRoot,
  Widgets::Widget* immediateRoot,
  const uint8_t swapChainLength)
  : mSwapChainLength(swapChainLength),
    mFUIRoot(actualRoot, immediateRoot) {}

Window::~Window() {
  if (mParentWindow) {
    std::erase(mParentWindow->mChildWindows, this);
  }
  for (auto* const child: mChildWindows) {
    child->mParentWindow = nullptr;
  }
}

void Window::SetParent(Window* const parent) {
  if (mParentWindow == parent) {
    return;
  }
  if (mParentWindow) {
    std::erase(mParentWindow->mChildWindows, this);
  }
  mParentWindow = parent;
  if (parent) {
    parent->OnNewChildWindow();
    parent->mChildWindows.push_back(this);
  }
  this->SetParent(parent ? parent->GetNativeHandle() : NativeHandle {});
}

void Window::OnNewChildWindow() {}

void Window::CloseChildWindows() {
  for (auto* const child: mChildWindows) {
    child->Close();
  }
}

void Window::Close() {
  CloseChildWindows();
  Widgets::PopupWindow::OnWindowClosing(this);
  RequestStop(EXIT_SUCCESS);
  Hide();
}

std::expected<void, int> Window::BeginFrame() {
  std::call_once(mGraphicsAPIFlag, [this]() {
    this->InitializeGraphicsAPI();
    this->InitializeWidgetTree();
  });
  // We may have failed since the last window message without it being directly
  // caused by a window message to this window.
  //
  // For example, popup windows can be closed by a click on their owner window.
  if (mExitCode.has_value()) {
    return std::unexpected {mExitCode.value()};
  }
  mBeginFrameTime = std::chrono::steady_clock::now();
  this->ProcessNativeEvents();
  if (mExitCode.has_value()) {
    return std::unexpected {mExitCode.value()};
  }
  FUI_ASSERT(!immediate_detail::tWindow);
  immediate_detail::tWindow = this;
  mFUIRoot.BeginFrame();
  return {};
}

void Window::WaitFrame(unsigned int minFPS, unsigned int maxFPS) const {
  if (minFPS == std::numeric_limits<unsigned int>::max()) {
    return;
  }

  if (mExitCode) {
    return;
  }

  constexpr std::chrono::microseconds SmoothAnimationInterval
    = std::chrono::microseconds(1'000'000 / 60);

  using time_point = std::chrono::steady_clock::time_point;

  const auto previousFrameAt = mBeginFrameTime;
  auto thisFrameAt = time_point::max();
  const auto req = this->GetFrameRateRequirement();
  if (req.RequiresSmoothAnimation()) {
    thisFrameAt = previousFrameAt + SmoothAnimationInterval;
  }
  if (const auto after = req.GetAfter()) {
    thisFrameAt = std::min(thisFrameAt, *after);
  }

  const time_point lowerBound = (maxFPS == 0)
    ? mBeginFrameTime
    : mBeginFrameTime + std::chrono::microseconds {1'000'000 / maxFPS};
  const time_point upperBound = (minFPS == 0)
    ? time_point::max()
    : mBeginFrameTime + std::chrono::microseconds {1'000'000 / minFPS};
  thisFrameAt = std::clamp(thisFrameAt, lowerBound, upperBound);

  const auto now = std::chrono::steady_clock::now();
  if (thisFrameAt < now) {
    return;
  }

  this->WaitFrameImpl(req.GetNativeWaitables(), thisFrameAt);
}

void Window::EndFrame() {
  mFUIRoot.EndFrame();

  FUI_ASSERT(immediate_detail::tWindow == this, "Improperly nested windows");
  const auto resetWindowAtExit = felly::scope_exit(
    [] { immediate_detail::tWindow = nullptr; });

  if (mExitCode) {
    this->HideWindow();
    return;
  }

  if (!this->GetNativeHandle()) [[unlikely]] {
    this->InitializeWindow();
    if (!this->GetNativeHandle()) {
      mExitCode = EXIT_FAILURE;
      return;
    }
  }

  const auto styles
    = mFUIRoot.GetImmediateRoot()
        ->GetStructuralChildren()
        .front()
        ->GetComputedStyle();

  StaticTheme::static_theme_detail::PushOverride(styles.WindowTheme());
  const auto popTheme
    = felly::scope_exit(&StaticTheme::static_theme_detail::PopOverride);

  if (const auto backdrop = styles.WindowBackdrop()) {
    this->SetBackdrop(*backdrop);
  } else if (
    const auto background = styles.BackgroundColor();
    background && background.value().IsAcrylicBrush()) {
    this->SetBackdrop(
      WindowBackdrops::Win32_InAppAcrylic {
        *background.value().GetAcrylicBrush()});
  } else {
    this->SetBackdrop(WindowBackdrops::AppWindow {});
  }

  this->Paint();
}

FrameRateRequirement Window::GetFrameRateRequirement() const {
  return mFUIRoot.GetFrameRateRequirement();
}

void Window::SetDefaultAction(const std::function<void()>& action) {
  mDefaultAction = action;
}

void Window::SetCancelAction(const std::function<void()>& action) {
  mCancelAction = action;
}
Widgets::Widget* Window::GetRootWidget() const noexcept {
  return GetRoot()->GetImmediateRoot();
}
FocusManager* Window::GetFocusManager() const noexcept {
  return GetRoot()->GetFocusManager();
}

void Window::Paint() {
  this->ResizeIfNeeded();

  {
    const auto painter = this->GetFramePainter(mFrameIndex);
    const auto renderer = painter->GetRenderer();
    const auto layer = renderer->ScopedLayer();
    renderer->Clear(this->GetClearColor());
    renderer->Scale(this->GetDPIScale());
    mFUIRoot.Paint(renderer, this->GetCanvasSize());
    if (IsDisabled()) {
      const auto theme = StaticTheme::GetCurrent();
      renderer->FillRect(
        StaticTheme::Common::SmokeFillColorDefaultBrush.Resolve(theme),
        this->GetCanvasSize());
    }
    // Useful for manually checking that rendering and input are aligned
    //
    // Indirectly tests that the client area and other aspects of geometry are
    // set correctly.
    //
    // Test with regular resizing, and maximizing/un-maximizing - this can
    // change the border calculations
    static constexpr bool DebugCursorMapping = false;
    if constexpr (DebugCursorMapping) {
      POINT cursor {};
      GetCursorPos(&cursor);
      const auto canvasCursor = NativePointToCanvasPoint({cursor.x, cursor.y});
      renderer->FillEllipse(
        Colors::Red, Rect::FromCenterAndSize(canvasCursor, {5, 5}));
    }
  }

  mFrameIndex = (mFrameIndex + 1) % mSwapChainLength;
}

void Window::ResetToFirstBackBuffer() {
  mFrameIndex = 0;
}

Widgets::Widget* Window::DispatchEvent(const MouseEvent& e) {
  return GetRoot()->DispatchEvent(e);
}

void Window::DispatchEvent(const KeyEvent& e) {
  const auto fm = GetRoot()->GetFocusManager();
  if (GetRoot()->DispatchEvent(e)) {
    return;
  }
  const auto pe = dynamic_cast<KeyPressEvent const*>(&e);
  if (!pe) {
    return;
  }
  if (fm->OnKeyPress(*pe)) {
    return;
  }

  using enum KeyCode;
  switch (pe->mKeyCode) {
    case Key_Escape:
      if (mCancelAction) {
        mCancelAction();
        return;
      }
      if (this->IsPopup()) {
        this->Close();
      }
      return;
    case Key_Return:
      if (mDefaultAction) {
        mDefaultAction();
      }
      return;
    default:
      break;
  }
}

void Window::DispatchEvent(const TextInputEvent& e) {
  std::ignore = GetRoot()->DispatchEvent(e);
}

}// namespace FredEmmott::GUI
