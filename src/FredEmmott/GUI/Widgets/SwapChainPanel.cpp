// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "SwapChainPanel.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include "FredEmmott/GUI/SwapChain_Resources.hpp"
#include "FredEmmott/GUI/Window.hpp"

#ifdef FUI_ENABLE_DIRECT2D
#include "FredEmmott/GUI/Direct2DRenderer.hpp"
#endif
#ifdef FUI_ENABLE_SKIA
#include "FredEmmott/GUI/SkiaRenderer.hpp"
#endif

namespace FredEmmott::GUI::Widgets {

SwapChainPanel::SwapChainPanel(Window* const window)
  : Widget(window, LiteralStyleClass {"SwapChainPanel"}, {}) {
  mResources.reset(new Resources(
    Resources::GuardedData {.mOwnerWindow = this->GetOwnerWindow()}));
}

SwapChainPanel::~SwapChainPanel() {
  mResources->mGuarded.lock()->mOwnerWindow = nullptr;
  mResources->mReady.test_and_set();
  mResources->mReady.notify_all();
}

SwapChain SwapChainPanel::GetSwapChain() const noexcept {
  return SwapChain {mResources};
}

void SwapChainPanel::SetFrameCallback(FrameCallback callback) {
  mFrameCallback = std::move(callback);
}

void SwapChainPanel::PaintOwnContent(
  Renderer* renderer,
  const Rect& rect,
  const Style&) const {
  const_cast<SwapChainPanel*>(this)->Init(renderer);

  const auto physicalLength = [renderer](const float length) -> uint16_t {
    const auto physical = renderer->GetPhysicalLength(length);
    if (!std::isfinite(physical) || physical <= 0) {
      return 0;
    }
    return static_cast<uint16_t>(std::min(
      std::ceil(physical), static_cast<float>(std::numeric_limits<uint16_t>::max())));
  };
  const BasicSize<uint16_t> size {
    physicalLength(rect.mSize.mWidth), physicalLength(rect.mSize.mHeight)};
  if (mFrameCallback) {
    mFrameCallback(GetSwapChain(), size);
  }

  auto lock = mResources->mGuarded.lock();
  std::erase_if(lock->mTreadmill, [](const Resources::TreadmillEntry& entry) {
    const auto producerComplete
      = !entry.mFence || entry.mFence->HaveCompleted(entry.mFenceValue);
    const auto rendererComplete
      = !entry.mCompletionFlag || entry.mCompletionFlag->IsComplete();
    return producerComplete && rendererComplete;
  });
  if (!lock->mPendingTextureIndex.empty()) {
    lock->mFrontTextureIndex = std::exchange(
      lock->mPendingTextureIndex, SwapChainIndex {});
  }
  if (lock->mFrontTextureIndex.empty()) {
    return;
  }
  auto& slot = lock->mTextures[lock->mFrontTextureIndex];
  if (!slot.mImportedTexture) {
    slot.mImportedTexture = renderer->ImportTexture(
      ImportedTexture::HandleKind::NTHandle,
      slot.mTexture->GetSharedHandle());
  }
  if (!slot.mDrawFence) {
    slot.mDrawFence = renderer->ImportFence(slot.mFenceHandle.get());
  }
  auto destinationRect = rect;
  const auto sourceWidth = static_cast<float>(slot.mSize.mWidth);
  const auto sourceHeight = static_cast<float>(slot.mSize.mHeight);
  if (rect.GetWidth() > 0 && rect.GetHeight() > 0 && sourceWidth > 0
      && sourceHeight > 0) {
    const auto scale = std::min(
      rect.GetWidth() / sourceWidth, rect.GetHeight() / sourceHeight);
    const Size destinationSize {sourceWidth * scale, sourceHeight * scale};
    destinationRect = Rect::FromCenterAndSize(rect.GetCenter(), destinationSize);
  }
  renderer->DrawTexture(
    Rect {Size {
      sourceWidth,
      sourceHeight}},
    destinationRect,
    slot.mImportedTexture.get(),
    slot.mDrawFence.get(),
    slot.mFenceValue);
  slot.mCompletionFlag = renderer->GetGPUCompletionFlagForCurrentFrame();
}

void SwapChainPanel::Init(Renderer* renderer) {
  if (mResources && mResources->mReady.test()) {
    return;
  }
  const auto initialized =
#ifdef FUI_ENABLE_DIRECT2D
    InitD3D11(renderer) ||
#endif
#ifdef FUI_ENABLE_SKIA
    InitSkia(renderer) ||
#endif
    false;
  FUI_ALWAYS_ASSERT(initialized);
  {
    auto guarded = mResources->mGuarded.lock();
    guarded->mTextureFactory = renderer->GetTextureFactory();
    FUI_ALWAYS_ASSERT(guarded->mTextureFactory);
  }
  FUI_ALWAYS_ASSERT(!mResources->mReady.test_and_set());
  mResources->mReady.notify_all();
}

#ifdef FUI_ENABLE_DIRECT2D
bool SwapChainPanel::InitD3D11(Renderer* raw) {
  const auto renderer = direct2d_renderer_cast(raw);
  if (!renderer) {
    return false;
  }
  return true;
}
#endif

#ifdef FUI_ENABLE_SKIA
bool SwapChainPanel::InitSkia(Renderer* rawRenderer) {
  const auto renderer = skia_renderer_cast(rawRenderer);
  if (!renderer) {
    return false;
  }
  return true;
}
#endif
}// namespace FredEmmott::GUI::Widgets