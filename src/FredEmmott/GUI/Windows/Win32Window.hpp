// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once
#include <Windows.ApplicationModel.Activation.h>
#include <Windows.h>
#include <d3d11.h>
#include <dcomp.h>
#include <dwmapi.h>
#include <uiautomationcore.h>
#include <wil/com.h>

#include <FredEmmott/GUI/Immediate/Root.hpp>
#include <FredEmmott/GUI/Point.hpp>
#include <FredEmmott/GUI/Window.hpp>
#include <chrono>
#include <expected>
#include <optional>
#include <variant>

namespace FredEmmott::GUI::Widgets {
class Widget;
class TitleBar;
}// namespace FredEmmott::GUI::Widgets

namespace FredEmmott::GUI {
class MicaController;
class DirectCompositionController;
class AcrylicController;

struct WindowOptions {
  enum class InitialShowState {
    UseSystemDefault,
    Normal,
    Minimized,
    Maximized,
  };

  std::string mTitle;

  Window::ResizeMode mHorizontalResizeMode = Window::ResizeMode::AllowGrow;
  Window::ResizeMode mVerticalResizeMode = Window::ResizeMode::Fixed;

  std::optional<WINDOWPLACEMENT> mInitialPlacement;
  InitialShowState mInitialShowState {InitialShowState::UseSystemDefault};

  std::string mClass;
  HWND mParentWindow {nullptr};

  DWORD mWindowStyle {WS_OVERLAPPEDWINDOW};
  DWORD mWindowExStyle {WS_EX_APPWINDOW | WS_EX_NOREDIRECTIONBITMAP};

  bool mAllowModernTitleBar = true;

  IDXGIFactory* mDXGIFactory {nullptr};
  LUID mAdapterID {};
};

class Win32Window;

struct WinMainOptions {
  struct Hooks {
    std::move_only_function<void()> mBeforeWindow;
    std::move_only_function<std::expected<std::unique_ptr<Win32Window>, int>(
      HINSTANCE instance,
      UINT showCommand,
      const WindowOptions&)>
      mCreateWindow;
    std::move_only_function<void(Win32Window&)> mBeforeMainLoop;
    std::move_only_function<void(Win32Window&, int exitCode)> mAfterMainLoop;
  };

  enum class COMMode {
    Uninitialized,
    WinRTSingleThreaded,
    WinRTMultiThreaded,// implies ApartmentThreaded
  };
  enum class COMCleanupMode {
    None,
    Uninitialize,
  };
  COMMode mCOMMode {COMMode::WinRTSingleThreaded};
  COMCleanupMode mCOMCleanupMode {COMCleanupMode::Uninitialize};

  Hooks mHooks {};
};

class Win32Window : public Window {
 public:
  using Options = WindowOptions;

  Win32Window() = delete;
  Win32Window(const Win32Window&) = delete;
  Win32Window(Win32Window&&) = delete;
  Win32Window& operator=(const Win32Window&) = delete;
  Win32Window& operator=(Win32Window&&) = delete;

  static std::unique_ptr<Win32Window>
  CreateAny(HINSTANCE hinstance, int showCommand, const Options& options = {});

  /** Main loop; continues until a stop is requested.
   *
   * Can be requested by:
   * - throwing an `ExitException`
   * - calling `Window::RequestStop()`
   */
  [[nodiscard]]
  static int WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPWSTR lpCmdLine,
    int nCmdShow,
    std::move_only_function<void(Win32Window&)> appTick,
    const WindowOptions& windowOptions = {},
    WinMainOptions options = {});

  ~Win32Window() override;

  [[nodiscard]]
  NativeHandle GetNativeHandle() const noexcept final {
    return {mHwnd ? mHwnd.get() : nullptr};
  }

  [[nodiscard]] std::string_view GetTitle() const noexcept {
    return mOptions.mTitle;
  }

  std::optional<std::string> GetClipboardText() const override;
  void SetClipboardText(std::string_view) const override;

  void SetParent(NativeHandle) final;
  void SetInitialPositionInNativeCoords(const NativePoint& native) final;
  void OffsetPositionToDescendant(Widgets::Widget* child) final;
  void ApplySizeConstraints();
  void ResizeToIdeal() override;

  NativePoint CanvasPointToNativePoint(const Point& canvas) const final;
  Point NativePointToCanvasPoint(const NativePoint& native) const final;

  std::unique_ptr<Window> CreatePopup() const final;

  void SetIsModal(bool modal);
  void SetResizeMode(ResizeMode horizontal, ResizeMode vertical) override;

  void MutateStyles(void (*)(DWORD* styles, DWORD* extendedStyles));

  void RequestImmediateFrame() override;

  void SetTitle(std::string_view) override;
  [[nodiscard]] bool SetSubtitle(std::string_view) override;

  [[nodiscard]]
  Widgets::TitleBar* GetTitleBar() const noexcept {
    return mTitleBar;
  }

 protected:
  static constexpr UINT SwapChainLength = 3;

  Win32Window(HINSTANCE instance, int showCommand, const Options& options);

  void SetBackdrop(const WindowBackdrop&) override;

  void DestroyWindow();

  void ProcessNativeEvents() override;
  void InitializeWindow() final;
  void HideWindow() final;
  void ResizeIfNeeded() final;
  Size GetCanvasSize() const final;
  float GetDPIScale() const final;
  Color GetClearColor() const final;
  void InitializeWidgetTree() override;

  virtual std::unique_ptr<Win32Window> CreatePopup(
    HINSTANCE instance,
    int showCommand,
    const Options& options) const = 0;
  /** Get the device we use to create the swapchain and manage the backdrop.
   *
   * As of Windows 11 25H2, this needs to be an ID3D11Device for full
   * compatibility. It should be on the same adapter as your actual rendering,
   * e.g. via shared IDXGIAdapater, or LUID match.
   *
   * While DirectComposition also supports an ID3D12CommandQueue,
   * Windows::UI::Composition does not, and the Acrylic backdrops require
   * Windows::UI::Composition
   */
  virtual IUnknown* GetGPUDeviceForComposition() const = 0;
  virtual void CreateRenderTargets() = 0;
  virtual void CleanupFrameContexts() = 0;
  virtual void OnDestroy();

  virtual void CopySoftwareBitmap(
    IDXGISurface* dest,
    const BasicPoint<uint32_t>& destOffset,
    const void* inputData,
    const BasicSize<uint32_t>& inputSize,
    uint32_t inputStride) = 0;

  [[nodiscard]]
  auto GetDXGIFactory() const noexcept {
    return mDXGIFactory.get();
  }

  /// Will return a null LUID if adapter was auto-selected
  [[nodiscard]]
  auto GetPreferredAdapterLUID() const noexcept {
    return mOptions.mAdapterID;
  }

  auto GetSwapChain() const noexcept {
    return mSwapChain.get();
  }

  bool IsPopup() const noexcept override {
    return (mOptions.mWindowStyle & WS_POPUP)
      || (mOptions.mWindowExStyle & WS_EX_TOOLWINDOW);
  }

  void SetIsToolTip() override;

  bool IsDisabled() const override {
    return mIsDisabled;
  }

  void WaitFrameImpl(
    std::span<const NativeWaitable>,
    std::chrono::steady_clock::time_point until) const final;

 private:
  enum class MouseTrackingArea {
    Client,
    NonClient,
  };
  template <class T>
  struct Dimensions {};
  struct ScreenMetrics {
    ScreenMetrics() = delete;
    ScreenMetrics(DWORD dpi);
    long mFrameX {};
    long mFrameY {};
    long mPaddedBorder {};
  };
  /** Conversions between coordinate systems.
   *
   * Windows gives us two different coordinate systems, and FUI expects them
   * to be in physical pixels:
   *
   * - Screen coordinates: (0, 0) is at the top left of the primary monitor;
   *   negative coordinates are possible
   * - Client coordinates: (0, 0) is at the top left of the client area of the
   *   window, which is generally the 'usable' area - it excludes title bar,
   *   borders, etc
   *
   * Then there's the canvas system:
   *
   * - (0, 0) is wherever we can actually paint
   * - it is in "Device Independent Pixels" (DIPs); for the win32 part of
   *   things, we are given a DPI, and we compare it to
   *   `USER_DEFAULT_SCREEN_DPI`; once we reach Widgets or Yoga though,
   *   coordinates are float, so we use a float 'DPI scale' instead
   * - to convert between the others, we need:
   *   - an offset (in physical pixels)
   *   - the DPI scale
   *
   * If we have no title bar or the default windows title bar, canvas (0, 0)
   * is client (0, 0); but if we have a custom title bar (non-client area), it's
   * slightly inside; the math here also depends on whether we're maximized or
   * not.
   *
   * Even if we're sticking with the client area, scroll wheel events are in
   * screen coordinates, and all non-client mouse events are in screen
   * coordinates - so, regardless of which 'mode' we're in, we'll:
   *
   * - normalize mouse input to screen coordinates (so we need a
   *   client-to-screen offset)
   * - once we have screen coordinates, normalize them again to 'canvas'
   *   coordinates
   *
   * Also, Yoga can figure out how big our canvas needs to be; we need to figure
   * out how big the Window needs to be to fit that canvas, i.e. how much
   * padding is needed.
   */
  struct Geometry {
    enum class Kind {
      WithNonClient,
      ClientAreaOnly,
    };
    Geometry() = delete;
    explicit Geometry(
      Kind kind,
      HWND,
      DWORD dpi,
      float dpiScale,
      const ScreenMetrics&);

    DWORD mDPI {};
    float mDPIScale {};

    RECT mWindowRect {};
    MARGINS mFrameMargins {};
    MARGINS mWindowMargins {};
    NativePoint mClientToScreenOffset {};
    NativePoint mScreenToCanvasOffset {};

    Size mCanvasSize {};

   private:
    void InitializeForNonClientCanvas(HWND, const ScreenMetrics&);
    void InitializeForClientCanvas(HWND, const ScreenMetrics&);
  };

  std::unique_ptr<Widgets::Widget> mActualRoot;
  Widgets::TitleBar* mTitleBar {nullptr};
  Widgets::Widget* mImmediateRoot {nullptr};

  DWORD mDPI {USER_DEFAULT_SCREEN_DPI};
  float mDPIScale {1.0f};
  ScreenMetrics mScreenMetrics {USER_DEFAULT_SCREEN_DPI};
  std::optional<Geometry> mGeometry;

  wil::com_ptr<IRawElementProviderFragmentRoot> mUIAProvider;
  HINSTANCE mInstanceHandle {nullptr};
  int mShowCommand {SW_SHOW};
  Options mOptions {};
  std::variant<std::monostate, NativePoint, WINDOWPLACEMENT> mInitialPlacement;

  wil::unique_event mFrameIntervalTimer;
  wil::unique_event mWaitFrameInterruptEvent;

  HWND mParentHwnd {nullptr};
  wil::unique_hwnd mHwnd;
  std::vector<HWND> mChildren;
  bool mNeedInitialShow {true};

  bool mIsToolTip {false};
  bool mIsModal {false};
  Widgets::Widget* mOffsetToChild {nullptr};
  bool mPendingResize {false};
  bool mTrackingMouseEvents {false};
  std::optional<uint16_t> mHighSurrogate;
  NativePoint mPosition {};

  wil::com_ptr<IDXGIFactory4> mDXGIFactory;
  wil::com_ptr<IDXGISwapChain1> mSwapChain;

  wil::com_ptr<ABI::Windows::System::IDispatcherQueue> mDispatcherQueue;
  wil::com_ptr<ABI::Windows::System::IDispatcherQueueController>
    mDispatcherQueueController;

  bool mHaveComposition {false};
  bool mIsDisabled {false};

  const wil::unique_hcursor mDefaultCursor {LoadCursorW(nullptr, IDC_ARROW)};
  const wil::unique_hcursor mPointerCursor {LoadCursorW(nullptr, IDC_HAND)};
  const wil::unique_hcursor mTextCursor {LoadCursorW(nullptr, IDC_IBEAM)};
  Cursor mWidgetCursorUnderMouse {};

  wil::unique_hicon mIcon;
  wil::unique_hicon mSmallIcon;

  struct CompositionControllers {
    std::unique_ptr<AcrylicController> mAcrylicController;
    std::unique_ptr<DirectCompositionController> mDirectCompositionController;
    std::unique_ptr<MicaController> mMicaController;
  };
  CompositionControllers mCompositionControllers;

  Win32Window(
    std::unique_ptr<Widgets::Widget> actualRoot,
    Widgets::Widget* immediateRoot,
    HINSTANCE instance,
    int showCommand,
    const Options& options);
  void ResizeSwapchain();
  void AdjustToWindowsTheme();
  void CreateNativeWindow();
  void InitializeWindowPosition();
  void InitializeDirectComposition();
  [[nodiscard]]
  SIZE GetInitialWindowSize() const;
  void TrackMouseEvent(MouseTrackingArea where);
  void UpdateGeometry(DWORD dpi = 0);
  [[nodiscard]] static MARGINS GetFrameMargins(HWND, DWORD dpi);
  [[nodiscard]]
  /// Return value indicates if the rect was modified
  bool ApplySizeConstraints(RECT* ncRect) const;

  std::optional<LRESULT> WMSizingProc(WPARAM wParam, LPARAM lParam);
  LRESULT
  WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
  std::optional<LRESULT>
  TitleBarWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
  static LRESULT
  StaticWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

  RECT CanvasRectToScreenRect(const Rect& canvasRect) const;

  static Win32Window& Get(HWND hwnd);

  // Windows gives us Client coords and Screen coords; normalize to Screen,
  // *then* figure out that maps to the Canvas.
  [[nodiscard]]
  MouseEvent MakeMouseEventFromClient(WPARAM wParam, LPARAM point);
  [[nodiscard]]
  MouseEvent MakeMouseEventFromScreen(WPARAM wParam, LPARAM lParam);
  MouseEvent MakeMouseEventFromScreen(WPARAM wParam, const POINT& screenPoint);
};
}// namespace FredEmmott::GUI
