// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include <d3d11.h>
#include <d3d11_4.h>

#include <FredEmmott/GUI.hpp>
#include <FredEmmott/GUI_detail/win32_detail.hpp>
#include <condition_variable>
#include <mutex>

#include "demo.hpp"

namespace fui = FredEmmott::GUI;
namespace fuii = fui::Immediate;
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;
namespace FredEmmott::GUI {
namespace win32_detail = ::FredEmmott::GUI_detail::win32_detail;
}

namespace {
struct TextureProducer {
  wil::unique_handle mTexture {};
  wil::unique_handle mFence {};
  std::atomic<uint64_t> mFenceValue {};
  bool mEarlySignal {false};

  static constexpr fui::Size Size {128, 128};

  void WaitUntilReady() {
    mReady.wait(false);
  }

  TextureProducer() {
    mThread = std::jthread {std::bind_front(&TextureProducer::Run, this)};
  }

 private:
  std::atomic_flag mReady;
  std::jthread mThread;

  void Run(const std::stop_token& stop) {
    using fui::win32_detail::CheckHResult;
    wil::com_ptr<ID3D11Device> basicDevice;
    wil::com_ptr<ID3D11DeviceContext> basicContext;
    CheckHResult(D3D11CreateDevice(
      nullptr,
      D3D_DRIVER_TYPE_HARDWARE,
      nullptr,
      D3D11_CREATE_DEVICE_SINGLETHREADED | D3D11_CREATE_DEVICE_BGRA_SUPPORT
#ifndef NDEBUG
        | D3D11_CREATE_DEVICE_DEBUG
#endif
      ,
      nullptr,
      0,
      D3D11_SDK_VERSION,
      basicDevice.put(),
      nullptr,
      basicContext.put()));
    const auto device = basicDevice.query<ID3D11Device5>();
    const auto context = basicContext.query<ID3D11DeviceContext4>();

    wil::com_ptr<ID3D11Fence> fence;
    CheckHResult(device->CreateFence(
      0, D3D11_FENCE_FLAG_SHARED, IID_PPV_ARGS(fence.put())));
    CheckHResult(
      fence->CreateSharedHandle(nullptr, GENERIC_ALL, nullptr, mFence.put()));

    wil::com_ptr<ID3D11Texture2D1> texture;
    constexpr D3D11_TEXTURE2D_DESC1 desc {
      .Width = static_cast<DWORD>(Size.mWidth),
      .Height = static_cast<DWORD>(Size.mHeight),
      .MipLevels = 1,
      .ArraySize = 1,
      .Format = DXGI_FORMAT_B8G8R8A8_UNORM,
      .SampleDesc = {1, 0},
      .BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET,
      .MiscFlags
      = D3D11_RESOURCE_MISC_SHARED_NTHANDLE | D3D11_RESOURCE_MISC_SHARED,
    };
    CheckHResult(device->CreateTexture2D1(&desc, nullptr, texture.put()));
    const auto resource = texture.query<IDXGIResource1>();
    CheckHResult(resource->CreateSharedHandle(
      nullptr, DXGI_SHARED_RESOURCE_READ, nullptr, mTexture.put()));

    wil::com_ptr<ID3D11RenderTargetView> rtv;
    CheckHResult(
      device->CreateRenderTargetView(texture.get(), nullptr, rtv.put()));

    static constexpr float Red[4] {1.f, 0.f, 0.f, 1.f};
    static constexpr float Green[4] {0.f, 1.f, 0.f, 1.f};
    static constexpr float White[4] {1.f, 1.f, 1.f, 1.f};

    while (!stop.stop_requested()) {
      const auto start = std::chrono::steady_clock::now();
      if (!mReady.test_and_set()) {
        mReady.notify_all();
      }
      ++mFenceValue;

      const auto offset
        = (std::chrono::duration_cast<std::chrono::milliseconds>(
             start.time_since_epoch())
             .count()
           / 10)
        % std::llround(Size.mWidth);
      const D3D11_RECT line {
        static_cast<LONG>(offset),
        0,
        static_cast<LONG>(offset + 1),
        static_cast<LONG>(Size.mHeight),
      };

      context->ClearRenderTargetView(rtv.get(), Red);
      context->ClearView(rtv.get(), White, &line, 1);
      if (mEarlySignal) {
        CheckHResult(context->Signal(fence.get(), mFenceValue));
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
      context->ClearRenderTargetView(rtv.get(), Green);
      context->ClearView(rtv.get(), White, &line, 1);
      if (!mEarlySignal) {
        CheckHResult(context->Signal(fence.get(), mFenceValue));
      }

      const auto elapsed = std::chrono::steady_clock::now() - start;
      std::this_thread::sleep_for(std::chrono::milliseconds(100) - elapsed);
    }
  }
};
struct SwapChainPusher {
  SwapChainPusher() {
    mThread = std::jthread {std::bind_front(&SwapChainPusher::Run, this)};
  }

  ~SwapChainPusher() {
    {
      const std::unique_lock lock(mMutex);
      mThread.request_stop();
    }
    mChanged.notify_all();
    mThread.join();
  }

  void SetState(
    fui::SwapChain swapChain,
    const fui::BasicSize<uint16_t> pixelSize,
    const bool earlySignal) {
    const std::unique_lock lock(mMutex);
    if (
      swapChain == mSwapChain && pixelSize == mPixelSize
      && earlySignal == mEarlySignal) {
      return;
    }
    mSwapChain = std::move(swapChain);
    mPixelSize = pixelSize;
    mEarlySignal = earlySignal;
    ++mRevision;
    mChanged.notify_all();
  }

 private:
  std::mutex mMutex;
  std::condition_variable mChanged;
  fui::SwapChain mSwapChain;
  fui::BasicSize<uint16_t> mPixelSize {};
  bool mEarlySignal {false};
  uint64_t mRevision {};
  wil::com_ptr<ID3D11Device5> mDevice;
  wil::com_ptr<ID3D11DeviceContext4> mContext;
  wil::com_ptr<ID3D11Fence> mFence;
  wil::unique_handle mFenceHandle;
  uint64_t mFenceValue {};
  std::jthread mThread;

  void Run(const std::stop_token& stop) {
    using fui::win32_detail::CheckHResult;
    wil::com_ptr<ID3D11Device> basicDevice;
    wil::com_ptr<ID3D11DeviceContext> basicContext;
    CheckHResult(D3D11CreateDevice(
      nullptr,
      D3D_DRIVER_TYPE_HARDWARE,
      nullptr,
      D3D11_CREATE_DEVICE_SINGLETHREADED | D3D11_CREATE_DEVICE_BGRA_SUPPORT
#ifndef NDEBUG
        | D3D11_CREATE_DEVICE_DEBUG
#endif
      ,
      nullptr,
      0,
      D3D11_SDK_VERSION,
      basicDevice.put(),
      nullptr,
      basicContext.put()));
    mDevice = basicDevice.query<ID3D11Device5>();
    mContext = basicContext.query<ID3D11DeviceContext4>();

    CheckHResult(mDevice->CreateFence(
      0, D3D11_FENCE_FLAG_SHARED, IID_PPV_ARGS(mFence.put())));
    CheckHResult(mFence->CreateSharedHandle(
      nullptr, GENERIC_ALL, nullptr, mFenceHandle.put()));

    std::unique_lock lock(mMutex);
    while (!stop.stop_requested()) {
      auto swapChain = mSwapChain;
      const auto pixelSize = mPixelSize;
      const auto earlySignal = mEarlySignal;
      const auto revision = mRevision;
      lock.unlock();
      const auto rendered
        = Render(std::move(swapChain), pixelSize, earlySignal);
      lock.lock();
      if (!rendered) {
        mChanged.wait(
          lock, [&] { return stop.stop_requested() || mRevision != revision; });
      } else {
        mChanged.wait_for(lock, std::chrono::milliseconds(100), [&] {
          return stop.stop_requested() || mRevision != revision;
        });
      }
    }
  }
  bool Render(
    fui::SwapChain swapChain,
    const fui::BasicSize<uint16_t> pixelSize,
    const bool earlySignal) {
    const auto begin = swapChain.BeginFrame(pixelSize);
    if (!begin) {
      return false;
    }

    using fui::win32_detail::CheckHResult;
    static constexpr float Red[4] {1.f, 0.f, 0.f, 1.f};
    static constexpr float Green[4] {0.f, 1.f, 0.f, 1.f};
    static constexpr float White[4] {1.f, 1.f, 1.f, 1.f};
    wil::com_ptr<ID3D11Texture2D> texture;
    CheckHResult(mDevice->OpenSharedResource1(
      begin->mTexture, IID_PPV_ARGS(texture.put())));
    wil::com_ptr<ID3D11RenderTargetView> rtv;
    CheckHResult(
      mDevice->CreateRenderTargetView(texture.get(), nullptr, rtv.put()));

    ++mFenceValue;
    const auto now = std::chrono::steady_clock::now();
    const auto offset
      = (std::chrono::duration_cast<std::chrono::milliseconds>(
           now.time_since_epoch())
           .count()
         / 10)
      % begin->mTextureSize.mWidth;
    const D3D11_RECT line {
      static_cast<LONG>(offset),
      0,
      static_cast<LONG>(offset + 1),
      static_cast<LONG>(begin->mTextureSize.mHeight),
    };

    mContext->ClearRenderTargetView(rtv.get(), Red);
    mContext->ClearView(rtv.get(), White, &line, 1);
    const fui::SwapChain::EndFrameInfo end {
      .mFence = mFenceHandle.get(),
      .mFenceValue = mFenceValue,
    };
    if (earlySignal) {
      CheckHResult(mContext->Signal(mFence.get(), mFenceValue));
    }
    mContext->ClearRenderTargetView(rtv.get(), Green);
    mContext->ClearView(rtv.get(), White, &line, 1);
    if (!earlySignal) {
      CheckHResult(mContext->Signal(mFence.get(), mFenceValue));
    }
    swapChain.EndFrame(*begin, end);
    return true;
  }
};

enum class BackdropKind {
  Mica,
  MicaAlt,
  Acrylic,
};
enum class BackdropTheme {
  Default,
  Dark,
  Light,
};

}// namespace

void demo_win32() {
  const auto scroll = fuii::BeginVScrollView().Scoped();
  const auto page = BeginDemoPage().Scoped();

  {
    fuii::Label("Window Backdrops").Subtitle();
    const auto card = BeginDemoCard().Scoped();

    static bool popupIsVisible = false;
    static BackdropKind backdropKind {};
    static BackdropTheme backdropTheme {};
    if (fuii::Button("Show Popup")) {
      popupIsVisible = true;
      backdropKind = BackdropKind::Mica;
      backdropTheme = BackdropTheme::Default;
    }

    if (
      const auto popup
      = fuii::BeginBasicPopupWindow(&popupIsVisible).Scoped()) {
      auto popupRoot = fuii::BeginVStackPanel().Scoped();
      {
        const auto group
          = fuii::BeginRadioButtons(&backdropKind, "Backdrop Kind").Scoped();

        std::ignore = fuii::RadioButton(BackdropKind::Mica, "Mica");
        std::ignore = fuii::RadioButton(BackdropKind::MicaAlt, "MicaAlt");
        // Given we use a true popup window, we can't see the difference between
        // 'desktop acrylic' and 'in-app acrylic'
        std::ignore = fuii::RadioButton(BackdropKind::Acrylic, "Acrylic");
      }
      {
        const auto group
          = fuii::BeginRadioButtons(&backdropTheme, "Backdrop Theme").Scoped();
        std::ignore = fuii::RadioButton(BackdropTheme::Default, "Default");
        std::ignore = fuii::RadioButton(BackdropTheme::Dark, "Dark");
        std::ignore = fuii::RadioButton(BackdropTheme::Light, "Light");
      }
      if (fuii::Button("Close")) {
        fuii::ClosePopupWindow();
      }

      const auto effectiveTheme = [](const BackdropTheme theme) {
        switch (theme) {
          case BackdropTheme::Default:
            return fui::StaticTheme::GetCurrent();
          case BackdropTheme::Dark:
            return fui::StaticTheme::Theme::Dark;
          case BackdropTheme::Light:
            return fui::StaticTheme::Theme::Light;
        }
        std::unreachable();
      }(backdropTheme);

      if (
        const auto hwnd
        = immediate_detail::tWindow->GetNativeHandle().mValue) {
        // TODO: make the Window* accessible from the BasicPopupWindowResult
        const BOOL isDarkMode
          = (effectiveTheme == fui::StaticTheme::Theme::Dark) ? TRUE : FALSE;
        fui::win32_detail::CheckHResult(DwmSetWindowAttribute(
          hwnd,
          DWMWA_USE_IMMERSIVE_DARK_MODE,
          &isDarkMode,
          sizeof(isDarkMode)));
      }

      const auto backdrop = [](const BackdropKind kind) -> fui::WindowBackdrop {
        using enum BackdropKind;
        switch (kind) {
          case Mica:
            return fui::WindowBackdrops::Win32_Mica {};
          case MicaAlt:
            return fui::WindowBackdrops::Win32_MicaAlt {};
          case Acrylic:
            return fui::WindowBackdrops::Win32_InAppAcrylic {
              fui::StaticTheme::AcrylicInAppFillColorDefaultBrush};
        }
        std::unreachable();
      }(backdropKind);
      popupRoot.Styled(
        fui::Style()
          .WindowBackdrop(backdrop)
          .WindowTheme(effectiveTheme)
          .BackgroundColor(fui::Colors::Transparent)
          .Padding(256));
    }
  }

  {
    fuii::Label("GPUTexture() - pull from D3D11").Subtitle();
    const auto card = BeginDemoCard().Scoped();

    static TextureProducer textureSource;
    static bool earlySignal {false};
    textureSource.WaitUntilReady();
    fuii::ToggleSwitch(&earlySignal).Caption("Early fence signal");
    textureSource.mEarlySignal = earlySignal;
    fuii::GPUTexture(
      fui::ImportedTexture::HandleKind::NTHandle,
      textureSource.mTexture.get(),
      textureSource.mFence.get(),
      textureSource.mFenceValue,
      fui::Rect {fui::Point {}, TextureProducer::Size})
      .Styled(
        fui::Style()
          .Width(TextureProducer::Size.mWidth)
          .Height(TextureProducer::Size.mHeight));
  }

  static float panelWidth {128};
  static float panelHeight {128};
  {
    fuii::Label("SwapChainPanel() - push from D3D11").Subtitle();
    const auto card = BeginDemoCard().Scoped();

    static bool active {false};
    static bool earlySignal {false};
    fuii::ToggleSwitch(&active).Caption("Active");
    fuii::ToggleSwitch(&earlySignal).Caption("Early fence signal");
    fuii::HSlider(&panelWidth, 64, 512).Caption("Panel width");
    fuii::HSlider(&panelHeight, 64, 512).Caption("Panel height");
    fuii::SwapChainPanel()
      .OnFrame(
        [isActive = active, signalEarly = earlySignal](
          fui::SwapChain swapChain, const fui::BasicSize<uint16_t> pixelSize) {
          static SwapChainPusher swapChainPusher;
          swapChainPusher.SetState(
            isActive ? std::move(swapChain) : fui::SwapChain {},
            pixelSize,
            signalEarly);
        })
      .Styled(fui::Style().Width(panelWidth).Height(panelHeight));
  }
}