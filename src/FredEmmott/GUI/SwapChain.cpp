// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "SwapChain.hpp"

#include "SwapChain_Resources.hpp"
#include "Widgets/SwapChainPanel.hpp"
#include "Window.hpp"
#include "FredEmmott/GUI_detail/win32_detail.hpp"

namespace FredEmmott::GUI {

SwapChain::~SwapChain() = default;

std::optional<SwapChain::BeginFrameInfo> SwapChain::BeginFrame(
  const BasicSize<uint16_t> size) {
  FUI_ASSERT(!mStrong);
  if (!size.mWidth || !size.mHeight) {
    return {};
  }
  mStrong = mWeak.lock();
  if (!mStrong) {
    return {};
  }

  mStrong->mReady.wait(false);
  bool hasOwner {};
  {
    auto guarded = mStrong->mGuarded.lock();
    hasOwner = guarded->mOwnerWindow != nullptr;
  }
  if (!hasOwner) {
    mStrong.reset();
    return {};
  }
  const auto frameNumber = mStrong->mNextFrameNumber++;
  const auto idx = frameNumber % SwapChainLength;
  std::shared_ptr<ImportedFence> fence;
  std::shared_ptr<GPUCompletionFlag> completion;
  uint64_t fenceValue {};
  bool resize {};
  {
    auto guarded = mStrong->mGuarded.lock();
    auto& slot = guarded->mTextures[idx];
    FUI_ALWAYS_ASSERT(!slot.mInUse);
    slot.mInUse = true;
    if (guarded->mContent && guarded->mContent->mTextureIndex == idx) {
      guarded->mContent.reset();
    }
    resize = slot.mSize != size;
    fence = slot.mFence;
    fenceValue = slot.mFenceValue;
    completion = slot.mCompletionFlag;
  }
  if (resize && fence) {
    fence->Wait(fenceValue);
  }
  if (completion) {
    completion->Wait();
  }

  auto guarded = mStrong->mGuarded.lock();
  auto& slot = guarded->mTextures[idx];
  if (resize) {
    if (slot.mTexture || slot.mImportedTexture || slot.mDrawFence) {
      guarded->mTreadmill.push_back({
        .mTexture = std::move(slot.mTexture),
        .mImportedTexture = std::move(slot.mImportedTexture),
        .mDrawFence = std::move(slot.mDrawFence),
        .mFence = slot.mFence,
        .mFenceValue = slot.mFenceValue,
        .mCompletionFlag = slot.mCompletionFlag,
      });
    }
    FUI_ALWAYS_ASSERT(guarded->mTextureFactory);
    slot.mTexture = guarded->mTextureFactory->CreateTexture(size);
    FUI_ALWAYS_ASSERT(slot.mTexture && slot.mTexture->GetSharedHandle());
    slot.mSize = size;
  }
  slot.mCompletionFlag.reset();
  return BeginFrameInfo {
    .mSequenceNumber = frameNumber,
    .mTextureSize = slot.mSize,
    .mIsNewTexture = resize,
    .mTexture = slot.mTexture->GetSharedHandle(),
  };
}

void SwapChain::EndFrame(const BeginFrameInfo& begin, const EndFrameInfo& end) {
  FUI_ASSERT(mStrong);

  const auto idx = begin.mSequenceNumber % SwapChainLength;
  FUI_ALWAYS_ASSERT(end.mFence);
  wil::unique_handle handle;
  if (!DuplicateHandle(
        GetCurrentProcess(),
        end.mFence,
        GetCurrentProcess(),
        handle.put(),
        0,
        FALSE,
        DUPLICATE_SAME_ACCESS)) {
    win32_detail::CheckHResult(HRESULT_FROM_WIN32(GetLastError()));
  }
  std::shared_ptr<ImportedTextureFactory> textureFactory;
  {
    auto guarded = mStrong->mGuarded.lock();
    textureFactory = guarded->mTextureFactory;
  }
  FUI_ALWAYS_ASSERT(textureFactory);
  auto fence = textureFactory->ImportFence(handle.get());
  {
    auto guarded = mStrong->mGuarded.lock();
    auto& slot = guarded->mTextures[idx];
    FUI_ALWAYS_ASSERT(
      slot.mInUse && slot.mTexture->GetSharedHandle() == begin.mTexture);
    if (slot.mDrawFence) {
      guarded->mTreadmill.push_back({
        .mDrawFence = std::move(slot.mDrawFence),
        .mFence = slot.mFence,
        .mFenceValue = slot.mFenceValue,
        .mCompletionFlag = std::move(slot.mCompletionFlag),
      });
    }
    slot.mFenceHandle = std::move(handle);
    slot.mFence = std::move(fence);
    slot.mFenceValue = end.mFenceValue;
    slot.mInUse = false;
    if (guarded->mOwnerWindow) {
      guarded->mContent = Widgets::SwapChainPanel::Submission {idx};
      guarded->mOwnerWindow->RequestImmediateFrame();
    }
  }
  mStrong.reset();
}

SwapChain::Resources::~Resources() {
  auto guarded = mGuarded.lock();
  for (auto& slot: guarded->mTextures) {
    if (slot.mFence) {
      slot.mFence->Wait(slot.mFenceValue);
    }
    if (slot.mCompletionFlag) {
      slot.mCompletionFlag->Wait();
    }
  }
  for (auto& entry: guarded->mTreadmill) {
    if (entry.mFence) {
      entry.mFence->Wait(entry.mFenceValue);
    }
    if (entry.mCompletionFlag) {
      entry.mCompletionFlag->Wait();
    }
  }
}

}// namespace FredEmmott::GUI