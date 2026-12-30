// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <Windows.h>

#include <chrono>
#include <expected>
#include <functional>
#include <memory>
#include <vector>

#include "Immediate/Root.hpp"
#include "Point.hpp"
#include "WindowBackdrop.hpp"

namespace FredEmmott::GUI::Widgets {
class Widget;
}// namespace FredEmmott::GUI::Widgets

namespace FredEmmott::GUI {

class Renderer;

class Window {
 public:
  class BasicFramePainter {
   public:
    virtual ~BasicFramePainter() = default;

    virtual Renderer* GetRenderer() noexcept = 0;
  };
  struct NativeHandle {
    HWND mValue {};
    constexpr operator HWND() const noexcept {
      return mValue;
    }

    constexpr operator bool() const noexcept {
      return mValue != nullptr;
    }
  };
  enum class ResizeMode {
    Fixed = 0,
    AllowShrink = 1,
    AllowGrow = 2,
    Allow = AllowShrink | AllowGrow,
  };
  Window(
    Widgets::Widget* actualRoot,
    Widgets::Widget* immediateRoot,
    uint8_t swapChainLength);
  virtual ~Window();

  [[nodiscard]]
  virtual std::unique_ptr<Window> CreatePopup() const = 0;
  virtual void SetParent(NativeHandle) = 0;
  void SetParent(Window*);
  [[nodiscard]]
  Window* GetParentWindow() const noexcept {
    return mParentWindow;
  }
  void CloseChildWindows();
  [[nodiscard]]
  const std::vector<Window*>& GetChildWindows() const noexcept {
    return mChildWindows;
  }
  void Close();
  virtual void SetTitle(std::string_view) = 0;
  // return false if window subtitles are not supported
  [[nodiscard]]
  virtual bool SetSubtitle(std::string_view) = 0;
  [[nodiscard]]
  virtual NativeHandle GetNativeHandle() const noexcept = 0;
  virtual void SetInitialPositionInNativeCoords(const NativePoint& native) = 0;
  virtual void OffsetPositionToDescendant(Widgets::Widget* child) = 0;
  /// Resize to the 'ideal' size
  virtual void ResizeToIdeal() = 0;
  [[nodiscard]]
  virtual bool IsDisabled() const = 0;
  virtual void SetResizeMode(ResizeMode horizontal, ResizeMode vertical) = 0;
  [[nodiscard]]
  virtual NativePoint CanvasPointToNativePoint(const Point& canvas) const = 0;
  [[nodiscard]]
  virtual Point NativePointToCanvasPoint(const NativePoint& native) const = 0;

  /// Start a frame, or provide an exit code.
  [[nodiscard]]
  std::expected<void, int> BeginFrame();
  void WaitFrame(unsigned int minFPS = 0, unsigned int maxFPS = 60) const;
  void EndFrame();
  [[nodiscard]]
  FrameRateRequirement GetFrameRateRequirement() const;
  /** Interrupts WaitFrame() if in progress, otherwise enqueues an additional
   * frame as soon as the current one is done */
  virtual void RequestImmediateFrame() = 0;

  void Hide() {
    this->HideWindow();
  }

  void RequestStop(int exitCode = EXIT_SUCCESS) {
    mExitCode = exitCode;
    this->RequestImmediateFrame();
  }

  virtual std::optional<std::string> GetClipboardText() const = 0;
  virtual void SetClipboardText(std::string_view) const = 0;

  void SetDefaultAction(const std::function<void()>&);
  void SetCancelAction(const std::function<void()>&);

  [[nodiscard]]
  virtual bool IsPopup() const noexcept = 0;
  virtual void SetIsToolTip() = 0;

  [[nodiscard]]
  Widgets::Widget* GetRootWidget() const noexcept;
  [[nodiscard]]
  FocusManager* GetFocusManager() const noexcept;

 protected:
  virtual void OnNewChildWindow();
  virtual void SetBackdrop(const WindowBackdrop&) = 0;
  virtual void ProcessNativeEvents() = 0;
  virtual void InitializeWindow() = 0;
  virtual void HideWindow() = 0;
  virtual std::unique_ptr<BasicFramePainter> GetFramePainter(
    uint8_t mFrameIndex) = 0;
  virtual void ResizeIfNeeded() = 0;
  virtual Size GetCanvasSize() const = 0;
  virtual float GetDPIScale() const = 0;
  virtual Color GetClearColor() const = 0;
  virtual void InitializeGraphicsAPI() = 0;
  virtual void InitializeWidgetTree() {}
  /** Wait for any of:
   *
   * - `RequestImmediateFrame()`
   * - user input
   * - the specified time to arrive
   *
   * `until` may be `time_point::max()` to wait indefinitely
   */
  virtual void WaitFrameImpl(
    std::span<const NativeWaitable>,
    std::chrono::steady_clock::time_point until) const = 0;

  // This is protected so it can be called outside the usual frame loop, e.g.
  // when resizing on Windows
  void Paint();
  std::optional<int> GetExitCode() const noexcept {
    return mExitCode;
  }

  auto GetRoot() const noexcept {
    return &mFUIRoot;
  }

  auto GetRoot() noexcept {
    return &mFUIRoot;
  }

  void ResetToFirstBackBuffer();

  void DispatchEvent(const KeyEvent&);
  void DispatchEvent(const TextInputEvent&);
  Widgets::Widget* DispatchEvent(const MouseEvent& e);

 private:
  uint8_t mSwapChainLength {};
  std::chrono::steady_clock::time_point mBeginFrameTime;
  uint8_t mFrameIndex {};// Used to index into mFrames; reset when buffer reset
  std::once_flag mGraphicsAPIFlag;

  std::optional<int> mExitCode;
  Immediate::Root mFUIRoot;
  Window* mParentWindow {};
  std::vector<Window*> mChildWindows;

  std::function<void()> mDefaultAction;
  std::function<void()> mCancelAction;
};

}// namespace FredEmmott::GUI