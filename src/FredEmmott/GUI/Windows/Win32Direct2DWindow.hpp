// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#pragma once

#include <d2d1_3.h>
#include <d3d11_4.h>
#include <dwrite.h>
#include <wil/com.h>

#include "FredEmmott/GUI/Direct2DRenderer.hpp"
#include "Win32Window.hpp"

namespace FredEmmott::GUI {
class Direct2DRenderer;

class Win32Direct2DWindow final : public Win32Window {
 public:
  Win32Direct2DWindow(
    HINSTANCE instance,
    UINT showCommand,
    const Options& options = {});
  ~Win32Direct2DWindow() override;

 protected:
  void InitializeGraphicsAPI() override;
  IUnknown* GetGPUDeviceForComposition() const override;
  void CreateRenderTargets() override;
  void CleanupFrameContexts() override;
  void CopySoftwareBitmap(
    IDXGISurface* dest,
    const BasicPoint<uint32_t>& destOffset,
    const void* inputData,
    const BasicSize<uint32_t>& inputSize,
    uint32_t inputStride) override;
  std::unique_ptr<Win32Window> CreatePopup(
    HINSTANCE instance,
    int showCommand,
    const Options& options) const override;

 private:
  struct DeviceResources {
    wil::com_ptr<ID3D11Device5> mD3DDevice;
    wil::com_ptr<ID3D11DeviceContext4> mD3DDeviceContext;
    wil::com_ptr<ID2D1Factory3> mD2DFactory;
    wil::com_ptr<ID2D1Device2> mD2DDevice;
    wil::com_ptr<ID2D1DeviceContext2> mD2DDeviceContext;
    wil::com_ptr<ID2D1StrokeStyle> mD2DStrokeStyleRoundCap;
    wil::com_ptr<ID2D1StrokeStyle> mD2DStrokeStyleSquareCap;
    wil::com_ptr<IDWriteFactory> mDWriteFactory;
  };
  struct FrameContext {
    wil::com_ptr<ID2D1Bitmap1> mD2DTargetBitmap;
    uint64_t mFenceValue {};
  };

  static std::shared_ptr<DeviceResources> GetSharedResources(
    IDXGIFactory4*,
    // may be null
    LUID preferredAdapter);
  std::shared_ptr<DeviceResources> mSharedResources;
  DeviceResources mDeviceResources {};

  Direct2DRenderer::DeviceResources mRendererDeviceResources {};

  // We're ultimately backed by D3D11, which exposes a single magical buffer
  // which automatically rotates to the front of the swapchain
  FrameContext mFrame {};

  wil::com_ptr<ID3D11Fence> mFence;
  uint64_t mUsedFenceValue {0};

  void InitializeD3D();
  void InitializeDirect2D();

  std::unique_ptr<BasicFramePainter> GetFramePainter(
    uint8_t frameIndex) override;
  class FramePainter;
  friend class FramePainter;

  void BeforePaintFrame(uint8_t frameIndex);
  void AfterPaintFrame(uint8_t frameIndex);
};
}// namespace FredEmmott::GUI
