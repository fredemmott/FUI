// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "Direct2DRenderer.hpp"

#include <d3d11.h>

#include <FredEmmott/GUI/Brush.hpp>
#include <FredEmmott/GUI/Color.hpp>
#include <FredEmmott/GUI/Font.hpp>
#include <FredEmmott/GUI/Rect.hpp>
#include <FredEmmott/GUI/SoftwareBitmap.hpp>
#include <felly/overload.hpp>
#include <felly/scope_exit.hpp>
#include <numbers>

#include "CornerRadius.hpp"
#include "assert.hpp"
#include "FredEmmott/GUI_detail/direct_write_detail/DirectWriteFontProvider.hpp"
#include "FredEmmott/GUI_detail/win32_detail.hpp"

using namespace FredEmmott::GUI_detail::direct_write_detail;
using namespace FredEmmott::GUI_detail::win32_detail;
using namespace FredEmmott::GUI_detail::font_detail;

namespace FredEmmott::GUI {

namespace {

template <std::floating_point T>
constexpr T DegreesToRadians(const T degrees) {
  return degrees * std::numbers::pi_v<float> / static_cast<T>(180);
}

struct ImportedDirect2DTexture : ImportedTexture {
  ~ImportedDirect2DTexture() override = default;

  HANDLE GetSharedHandle() const noexcept override {
    return mSharedHandle.get();
  }

  wil::unique_handle mSharedHandle;
  wil::com_ptr<ID3D11Texture2D> mNativeTexture;
  wil::com_ptr<ID2D1Bitmap1> mBitmap;
};

struct ImportedDirect3DFence : ImportedFence {
  ~ImportedDirect3DFence() override = default;
  wil::com_ptr<ID3D11Fence> mFence;
  void Wait(uint64_t value) override;
  bool HaveCompleted(uint64_t value) const override {
    return mFence->GetCompletedValue() >= value;
  }
};

struct Direct2DTextureFactory final : ImportedTextureFactory {
  explicit Direct2DTextureFactory(ID3D11Device5* const device)
    : mDevice(device) {}

  wil::com_ptr<ID3D11Device5> mDevice;

  std::unique_ptr<ImportedTexture> CreateTexture(
    const BasicSize<uint16_t> size) const override {
    const D3D11_TEXTURE2D_DESC1 desc {
      .Width = size.mWidth,
      .Height = size.mHeight,
      .MipLevels = 1,
      .ArraySize = 1,
      .Format = DXGI_FORMAT_B8G8R8A8_UNORM,
      .SampleDesc = {1, 0},
      .BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET,
      .MiscFlags
      = D3D11_RESOURCE_MISC_SHARED_NTHANDLE | D3D11_RESOURCE_MISC_SHARED,
    };
    wil::com_ptr<ID3D11Texture2D1> texture;
    CheckHResult(mDevice->CreateTexture2D1(&desc, nullptr, texture.put()));
    auto ret = std::make_unique<ImportedDirect2DTexture>();
    CheckHResult(texture.query<IDXGIResource1>()->CreateSharedHandle(
      nullptr,
      DXGI_SHARED_RESOURCE_READ | DXGI_SHARED_RESOURCE_WRITE,
      nullptr,
      ret->mSharedHandle.put()));
    ret->mNativeTexture = texture.query<ID3D11Texture2D>();
    return ret;
  }

  std::shared_ptr<ImportedFence> ImportFence(
    HANDLE const handle) const override {
    auto ret = std::make_shared<ImportedDirect3DFence>();
    CheckHResult(
      mDevice->OpenSharedFence(handle, IID_PPV_ARGS(ret->mFence.put())));
    return ret;
  }
};

void ImportedDirect3DFence::Wait(const uint64_t value) {
  // A null event handle makes this a blocking wait
  CheckHResult(mFence->SetEventOnCompletion(value, nullptr));
}

}// namespace

Direct2DRenderer::Direct2DRenderer(
  const DWORD dpi,
  const DeviceResources& resources,
  std::shared_ptr<GPUCompletionFlag> frameCompletionFlag)
  : mDPI(dpi),
    mDPIScale(dpi / static_cast<FLOAT>(USER_DEFAULT_SCREEN_DPI)),
    mDeviceResources(resources),
    mFrameCompletionFlag(std::move(frameCompletionFlag)) {}

Direct2DRenderer::~Direct2DRenderer() {
  FUI_ASSERT(mStateStack.empty());
}

std::shared_ptr<ImportedTextureFactory> Direct2DRenderer::GetTextureFactory()
  const {
  return std::make_shared<Direct2DTextureFactory>(mDeviceResources.mD3DDevice);
}

void Direct2DRenderer::PushLayer(const float alpha) {
  mStateStack.emplace();
  auto& state = mStateStack.top();
  const auto ctx = mDeviceResources.mD2DDeviceContext;
  ctx->GetTransform(&state.mTransform);

  // 99.9% opaque is close enough to fully opaque
  const bool isFullyOpaque = std::abs(alpha - 1.0f) < 0.001;
  if (isFullyOpaque) {
    return;
  }

  const D2D1_LAYER_PARAMETERS1 params {
    .contentBounds = D2D1::InfiniteRect(),
    .maskAntialiasMode = D2D1_ANTIALIAS_MODE_ALIASED,
    .opacity = alpha,
  };

  ctx->PushLayer(&params, nullptr);
  state.mHaveNativeLayer = true;
}

void Direct2DRenderer::PopLayer() {
  const auto pop = felly::scope_exit([this] { mStateStack.pop(); });

  const auto ctx = mDeviceResources.mD2DDeviceContext;

  auto& state = mStateStack.top();
  if (state.mHaveNativeLayer) {
    ctx->PopLayer();
  }
  ctx->SetTransform(state.mTransform);
}

void Direct2DRenderer::PushClipRect(const Rect& rect) {
  mDeviceResources.mD2DDeviceContext->PushAxisAlignedClip(
    rect, D2D1_ANTIALIAS_MODE_ALIASED);
}

void Direct2DRenderer::PopClipRect() {
  mDeviceResources.mD2DDeviceContext->PopAxisAlignedClip();
}

void Direct2DRenderer::Scale(float x, float y) {
  if (
    std::abs(x - 1.0f) <= std::numeric_limits<float>::epsilon()
    && std::abs(y - 1.0f) <= std::numeric_limits<float>::epsilon()) {
    return;
  }
  this->PostTransform(D2D1::Matrix3x2F::Scale(x, y));
}

void Direct2DRenderer::Translate(const Point& point) {
  if (
    std::max(point.mX, point.mY) < std::numeric_limits<float>::epsilon()
    && std::min(point.mX, point.mY) > -std::numeric_limits<float>::epsilon()) {
    return;
  }
  this->PostTransform(D2D1::Matrix3x2F::Translation(point.mX, point.mY));
}

void Direct2DRenderer::Rotate(const float degrees, const Point& center) {
  this->PostTransform(
    D2D1::Matrix3x2F::Rotation(degrees, center.as<D2D1_POINT_2F>()));
}

void Direct2DRenderer::FillRect(const Brush& brush, const Rect& rect) {
  mDeviceResources.mD2DDeviceContext->FillRectangle(
    rect, brush.as<ID2D1Brush*>(this, rect));
}

void Direct2DRenderer::StrokeRect(
  const Brush& brush,
  const Rect& rect,
  const float thickness) {
  mDeviceResources.mD2DDeviceContext->DrawRectangle(
    rect,
    brush.as<ID2D1Brush*>(this, rect),
    thickness == 0 ? 1 : thickness,
    nullptr);
}
void Direct2DRenderer::DrawLine(
  const Brush& brush,
  const Point& start,
  const Point& end,
  const float thickness,
  const StrokeCap strokeCap) {
  mDeviceResources.mD2DDeviceContext->DrawLine(
    start.as<D2D1_POINT_2F>(),
    end.as<D2D1_POINT_2F>(),
    brush.as<ID2D1Brush*>(this, {start, end}),
    thickness == 0 ? 1 : thickness,
    GetStrokeStyle(strokeCap));
}

void Direct2DRenderer::FillRoundedRect(
  const Brush& brush,
  const Rect& rect,
  const CornerRadius& radii) {
  if (radii.IsUniform()) {
    const auto radius = radii.GetUniformValue();
    mDeviceResources.mD2DDeviceContext->FillRoundedRectangle(
      {rect, radius, radius}, brush.as<ID2D1Brush*>(this, rect));
    return;
  }

  const auto path = MakeRoundedRectPathGeometry(rect, radii, EdgeFlags::All);
  mDeviceResources.mD2DDeviceContext->FillGeometry(
    path.get(), brush.as<ID2D1Brush*>(this, rect), nullptr);
}

void Direct2DRenderer::StrokeRoundedRect(
  const Brush& brush,
  const Rect& rect,
  const CornerRadius& radii,
  const EdgeFlags edges,
  const float thickness) {
  FUI_ASSERT(
    edges != EdgeFlags::None,
    "Should never call StrokeRoundedRect if there's nothing to do");
  if (radii.IsUniform() && edges == EdgeFlags::All) {
    const auto radius = radii.GetUniformValue();
    mDeviceResources.mD2DDeviceContext->DrawRoundedRectangle(
      {rect, radius, radius},
      brush.as<ID2D1Brush*>(this, rect),
      thickness,
      nullptr);
    return;
  }

  const auto path = MakeRoundedRectPathGeometry(rect, radii, edges);
  mDeviceResources.mD2DDeviceContext->DrawGeometry(
    path.get(), brush.as<ID2D1Brush*>(this, rect), thickness);
}

void Direct2DRenderer::StrokeArc(
  const Brush& brush,
  const Rect& rect,
  const float startAngle,
  const float sweepAngle,
  const float thickness,
  const StrokeCap strokeCap) {
  if (
    strokeCap == StrokeCap::None
    && std::abs(sweepAngle) < std::numeric_limits<float>::epsilon()) {
    return;
  }

  const auto center = rect.GetCenter();
  const auto radiusX = rect.GetWidth() / 2;
  const auto radiusY = rect.GetHeight() / 2;
  const auto endAngle = startAngle + sweepAngle;

  const D2D1_POINT_2F startPoint {
    center.mX + radiusX * std::cos(DegreesToRadians(startAngle)),
    center.mY + radiusY * std::sin(DegreesToRadians(startAngle)),
  };
  const D2D1_POINT_2F endPoint {
    center.mX + radiusX * std::cos(DegreesToRadians(endAngle)),
    center.mY + radiusY * std::sin(DegreesToRadians(endAngle)),
  };

  wil::com_ptr<ID2D1PathGeometry> path;
  CheckHResult(mDeviceResources.mD2DFactory->CreatePathGeometry(&path));
  wil::com_ptr<ID2D1GeometrySink> sink;
  CheckHResult(path->Open(&sink));

  sink->BeginFigure(startPoint, D2D1_FIGURE_BEGIN_HOLLOW);
  const D2D1_ARC_SEGMENT arc {
    .point = endPoint,
    .size = {radiusX, radiusY},
    .rotationAngle = 0.0f,
    .sweepDirection = sweepAngle > 0 ? D2D1_SWEEP_DIRECTION_CLOCKWISE
                                     : D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE,
    .arcSize
    = std::abs(sweepAngle) > 180 ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL,
  };
  sink->AddArc(arc);
  sink->EndFigure(D2D1_FIGURE_END_OPEN);
  CheckHResult(sink->Close());

  mDeviceResources.mD2DDeviceContext->DrawGeometry(
    path.get(),
    brush.as<ID2D1Brush*>(this, rect),
    thickness,
    GetStrokeStyle(strokeCap));
}

void Direct2DRenderer::StrokeEllipse(
  const Brush& brush,
  const Rect& rect,
  const float thickness) {
  constexpr auto Epsilon = std::numeric_limits<float>::epsilon();
  if (
    rect.GetWidth() < Epsilon || rect.GetHeight() < Epsilon
    || thickness < Epsilon) {
    return;
  }

  const D2D1_ELLIPSE ellipse {
    rect.GetCenter().as<D2D1_POINT_2F>(),
    rect.GetWidth() / 2,
    rect.GetHeight() / 2,
  };
  mDeviceResources.mD2DDeviceContext->DrawEllipse(
    ellipse, brush.as<ID2D1Brush*>(this, rect), thickness, nullptr);
}

void Direct2DRenderer::DrawText(
  const Brush& brush,
  const Rect& brushRect,
  const Font& font,
  std::string_view text,
  const Point& baseline) {
  if (text.empty()) {
    return;
  }
  const auto wideText = Utf8ToWide(text);
  const auto props = font.as<DirectWriteFont>();
  const auto tf = props.GetTextFormat();
  mDeviceResources.mD2DDeviceContext->DrawText(
    wideText.data(),
    wideText.size(),
    tf,
    Rect {
      baseline,
      Size {std::numeric_limits<float>::infinity(), font.GetMetrics().mAscent}},
    brush.as<ID2D1Brush*>(this, brushRect),
    D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT,
    DWRITE_MEASURING_MODE_NATURAL);
}

std::unique_ptr<ImportedTexture> Direct2DRenderer::ImportTexture(
  const ImportedTexture::HandleKind kind,
  HANDLE const handle) const {
  using enum ImportedTexture::HandleKind;

  wil::com_ptr<ID3D11Texture2D> texture;
  const auto d3d = mDeviceResources.mD3DDevice;
  switch (kind) {
    case LegacySharedHandle:
      CheckHResult(
        d3d->OpenSharedResource(handle, IID_PPV_ARGS(texture.put())));
      break;
    case NTHandle:
      CheckHResult(
        d3d->OpenSharedResource1(handle, IID_PPV_ARGS(texture.put())));
      break;
  }
  const auto surface = texture.query<IDXGISurface>();
  wil::com_ptr<ID2D1Bitmap1> bitmap;
  CheckHResult(mDeviceResources.mD2DDeviceContext->CreateBitmapFromDxgiSurface(
    surface.get(), nullptr, bitmap.put()));
  auto ret = std::make_unique<ImportedDirect2DTexture>();
  ret->mNativeTexture = std::move(texture);
  ret->mBitmap = std::move(bitmap);
  return ret;
}

std::unique_ptr<ImportedTexture> Direct2DRenderer::ImportSoftwareBitmap(
  const SoftwareBitmap& in) const {
  using PL = SoftwareBitmap::PixelLayout;
  using AF = SoftwareBitmap::AlphaFormat;
  FUI_ASSERT(in.mPixelLayout == PL::BGRA32);
  FUI_ASSERT(in.mAlphaFormat == AF::Premultiplied);

  float dpiX {};
  float dpiY {};
  mDeviceResources.mD2DDeviceContext->GetDpi(&dpiX, &dpiY);

  const auto props = D2D1::BitmapProperties1(
    D2D1_BITMAP_OPTIONS_NONE,
    D2D1::PixelFormat(
      DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
    dpiX,
    dpiY);
  const auto pitch = static_cast<uint32_t>(in.mWidth) * 4;// 32 bpp = 4 bytes

  wil::com_ptr<ID2D1Bitmap1> out;
  CheckHResult(mDeviceResources.mD2DDeviceContext->CreateBitmap(
    D2D1_SIZE_U {in.mWidth, in.mHeight},
    in.mData.data(),
    pitch,
    &props,
    out.put()));
  auto ret = std::make_unique<ImportedDirect2DTexture>();
  ret->mBitmap = std::move(out);
  return ret;
}

std::unique_ptr<ImportedFence> Direct2DRenderer::ImportFence(
  HANDLE const handle) const {
  wil::com_ptr<ID3D11Fence> fence;
  CheckHResult(mDeviceResources.mD3DDevice->OpenSharedFence(
    handle, IID_PPV_ARGS(fence.put())));
  auto ret = std::make_unique<ImportedDirect3DFence>();
  ret->mFence = std::move(fence);
  return ret;
}

void Direct2DRenderer::DrawTexture(
  const Rect& sourceRect,
  const Rect& destRect,
  ImportedTexture* const rawTexture,
  ImportedFence* const rawFence,
  uint64_t fenceValue) {
#ifdef FUI_DEBUG
#define IMPL_CAST dynamic_cast
#else
#define IMPL_CAST static_cast
#endif
  FUI_ASSERT(rawTexture);
  const auto texture
    = IMPL_CAST<ImportedDirect2DTexture*>(rawTexture)->mBitmap.get();

  FUI_ASSERT(texture);
  if (rawFence) {
    FUI_ASSERT(fenceValue > 0, "A wait for fence 0 always succeeds");
    const auto fence
      = IMPL_CAST<ImportedDirect3DFence*>(rawFence)->mFence.get();
    FUI_ASSERT(fence);
    CheckHResult(mDeviceResources.mD3DDeviceContext->Wait(fence, fenceValue));
  }
  mDeviceResources.mD2DDeviceContext->DrawBitmap(
    texture,
    destRect,
    1.0,
    D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR,
    sourceRect,
    nullptr);
}

std::shared_ptr<GPUCompletionFlag>
Direct2DRenderer::GetGPUCompletionFlagForCurrentFrame() const {
  return mFrameCompletionFlag;
}

void Direct2DRenderer::PostTransform(const D2D1_MATRIX_3X2_F& transform) {
  const auto ctx = mDeviceResources.mD2DDeviceContext;
  D2D1_MATRIX_3X2_F combined {};
  ctx->GetTransform(&combined);
  combined = transform * combined;
  ctx->SetTransform(combined);
}
ID2D1StrokeStyle* Direct2DRenderer::GetStrokeStyle(const StrokeCap cap) const {
  switch (cap) {
    case StrokeCap::None:
      return nullptr;
    case StrokeCap::Round:
      return mDeviceResources.mD2DStrokeStyleRoundCap;
    case StrokeCap::Square:
      return mDeviceResources.mD2DStrokeStyleSquareCap;
  }
  FUI_FATAL("Invalid cap style: {}", std::to_underlying(cap));
}
wil::com_ptr<ID2D1PathGeometry> Direct2DRenderer::MakeRoundedRectPathGeometry(
  const Rect& rect,
  const CornerRadius& radii,
  const EdgeFlags edges) const {
  static constexpr auto Epsilon = std::numeric_limits<float>::epsilon();

  FUI_ASSERT(
    !radii.IsUniform(),
    "Should use more efficient painting approaches for uniform corner radii");

  const auto topLeftRadius = radii.GetTopLeft();
  const auto topRightRadius = radii.GetTopRight();
  const auto bottomRightRadius = radii.GetBottomRight();
  const auto bottomLeftRadius = radii.GetBottomLeft();

  wil::com_ptr<ID2D1PathGeometry> path;
  CheckHResult(mDeviceResources.mD2DFactory->CreatePathGeometry(&path));
  wil::com_ptr<ID2D1GeometrySink> sink;
  CheckHResult(path->Open(&sink));

  bool isFigureOpen = false;
  const auto MaybeStartFigure = [&](const Point& pt) {
    if (isFigureOpen)
      return;
    sink->BeginFigure(pt.as<D2D1_POINT_2F>(), D2D1_FIGURE_BEGIN_FILLED);
    isFigureOpen = true;
  };

  const auto MaybeEndFigure = [&]() {
    if (!isFigureOpen)
      return;
    sink->EndFigure(D2D1_FIGURE_END_OPEN);
    isFigureOpen = false;
  };

  if ((edges & EdgeFlags::Top) == EdgeFlags::Top) {
    MaybeStartFigure(rect.GetTopLeft() + Point {topLeftRadius, 0});
    sink->AddLine(
      (rect.GetTopRight() - Point {topRightRadius, 0}).as<D2D1_POINT_2F>());
  } else {
    FUI_ASSERT(topLeftRadius < Epsilon);
    FUI_ASSERT(topRightRadius < Epsilon);
    // No MaybeEndFigure as the top edge is first
  }

  if (topRightRadius > Epsilon) {
    FUI_ASSERT((edges & EdgeFlags::Top) == EdgeFlags::Top);
    FUI_ASSERT((edges & EdgeFlags::Right) == EdgeFlags::Right);
    FUI_ASSERT(isFigureOpen);
    sink->AddArc({
      (rect.GetTopRight() + Point {0, topRightRadius}).as<D2D1_POINT_2F>(),
      {topRightRadius, topRightRadius},
      0,
      D2D1_SWEEP_DIRECTION_CLOCKWISE,
      D2D1_ARC_SIZE_SMALL,
    });
  }

  if ((edges & EdgeFlags::Right) == EdgeFlags::Right) {
    MaybeStartFigure(rect.GetTopRight() + Point {0, topRightRadius});
    sink->AddLine((rect.GetBottomRight() - Point {0, bottomRightRadius})
                    .as<D2D1_POINT_2F>());
  } else {
    FUI_ASSERT(topRightRadius < Epsilon);
    FUI_ASSERT(bottomRightRadius < Epsilon);
    MaybeEndFigure();
  }

  if (bottomRightRadius > Epsilon) {
    FUI_ASSERT((edges & EdgeFlags::Right) == EdgeFlags::Right);
    FUI_ASSERT((edges & EdgeFlags::Bottom) == EdgeFlags::Bottom);
    FUI_ASSERT(isFigureOpen);
    sink->AddArc({
      (rect.GetBottomRight() - Point {bottomRightRadius, 0})
        .as<D2D1_POINT_2F>(),
      {bottomRightRadius, bottomRightRadius},
      0,
      D2D1_SWEEP_DIRECTION_CLOCKWISE,
      D2D1_ARC_SIZE_SMALL,
    });
  }

  if ((edges & EdgeFlags::Bottom) == EdgeFlags::Bottom) {
    MaybeStartFigure(rect.GetBottomRight() - Point {bottomRightRadius, 0});
    sink->AddLine(
      (rect.GetBottomLeft() + Point {bottomLeftRadius, 0}).as<D2D1_POINT_2F>());
  } else {
    FUI_ASSERT(bottomRightRadius < Epsilon);
    FUI_ASSERT(bottomLeftRadius < Epsilon);
    MaybeEndFigure();
  }

  if (bottomLeftRadius > Epsilon) {
    FUI_ASSERT((edges & EdgeFlags::Bottom) == EdgeFlags::Bottom);
    FUI_ASSERT((edges & EdgeFlags::Left) == EdgeFlags::Left);
    FUI_ASSERT(isFigureOpen);
    sink->AddArc({
      (rect.GetBottomLeft() - Point {0, bottomLeftRadius}).as<D2D1_POINT_2F>(),
      {bottomLeftRadius, bottomLeftRadius},
      0,
      D2D1_SWEEP_DIRECTION_CLOCKWISE,
      D2D1_ARC_SIZE_SMALL,
    });
  }

  if ((edges & EdgeFlags::Left) == EdgeFlags::Left) {
    MaybeStartFigure(rect.GetBottomLeft() - Point {0, bottomLeftRadius});
    sink->AddLine(
      (rect.GetTopLeft() + Point {0, topLeftRadius}).as<D2D1_POINT_2F>());
  } else {
    FUI_ASSERT(bottomRightRadius < Epsilon);
    FUI_ASSERT(bottomLeftRadius < Epsilon);
    MaybeEndFigure();
  }

  if (topLeftRadius > Epsilon) {
    FUI_ASSERT((edges & EdgeFlags::Left) == EdgeFlags::Left);
    FUI_ASSERT((edges & EdgeFlags::Top) == EdgeFlags::Top);
    FUI_ASSERT(isFigureOpen);
    sink->AddArc({
      (rect.GetTopLeft() + Point {topLeftRadius, 0}).as<D2D1_POINT_2F>(),
      {topLeftRadius, topLeftRadius},
      0,
      D2D1_SWEEP_DIRECTION_CLOCKWISE,
      D2D1_ARC_SIZE_SMALL,
    });
  }

  if (edges == EdgeFlags::All) {
    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
  } else {
    MaybeEndFigure();
  }
  CheckHResult(sink->Close());
  return path;
}

void Direct2DRenderer::Clear(const Color& color) {
  mDeviceResources.mD2DDeviceContext->Clear(color.as<D2D1_COLOR_F>());
}

}// namespace FredEmmott::GUI
