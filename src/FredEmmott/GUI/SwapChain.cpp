// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "SwapChain.hpp"

#include <cstddef>
#include <utility>

#include "FredEmmott/GUI_detail/win32_detail.hpp"
#include "SwapChain_Resources.hpp"
#include "Window.hpp"

namespace FredEmmott::GUI {
namespace win32_detail = ::FredEmmott::GUI_detail::win32_detail;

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
  bool hasOwner;
  {
    auto guarded = mStrong->mGuarded.lock();
    hasOwner = guarded->mOwnerWindow != nullptr;
  }
  if (!hasOwner) {
    mStrong.reset();
    return {};
  }
  SwapChainIndex idx {};
  uint64_t frameNumber {};
  std::shared_ptr<ImportedFence> fence;
  std::shared_ptr<GPUCompletionFlag> completion;
  uint64_t fenceValue {};
  bool resize {};
  bool available {};
  {
    auto guarded = mStrong->mGuarded.lock();
    const auto firstSequenceNumber = guarded->mNextProducerSequenceNumber;
    for (std::size_t offset = 0;
         offset < static_cast<std::size_t>(SwapChainLength);
         ++offset) {
      const auto candidateFrameNumber = firstSequenceNumber + offset;
      const SwapChainIndex candidate {
        static_cast<uint8_t>(candidateFrameNumber % SwapChainLength)};
      const auto& candidateSlot = guarded->mTextures[candidate];
      if (candidateSlot.mInUse || candidate == guarded->mFrontTextureIndex) {
        continue;
      }
      idx = candidate;
      frameNumber = candidateFrameNumber;
      break;
    }
    if (!idx.empty()) {
      auto& slot = guarded->mTextures[idx];
      if (idx == guarded->mPendingTextureIndex) {
        guarded->mPendingTextureIndex = {};
      }
      slot.mInUse = true;
      slot.mInUseSequenceNumber = frameNumber;
      slot.mLastSubmittedFrame.reset();
      guarded->mNextProducerSequenceNumber = frameNumber + 1;
      resize = slot.mSize != size;
      fence = slot.mFence;
      fenceValue = slot.mFenceValue;
      completion = slot.mCompletionFlag;
      available = true;
    }
  }
  if (!available) {
    mStrong.reset();
    return {};
  }
  if (fence) {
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

  const SwapChainIndex idx {
    static_cast<uint8_t>(begin.mSequenceNumber % SwapChainLength)};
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
      slot.mInUse && slot.mInUseSequenceNumber == begin.mSequenceNumber
      && slot.mTexture->GetSharedHandle() == begin.mTexture);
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
    slot.mLastSubmittedFrame = begin.mSequenceNumber;
    slot.mInUseSequenceNumber = 0;

    const auto isNewerThanFront = [&] {
      if (guarded->mFrontTextureIndex.empty()) {
        return true;
      }
      const auto& frontSlot = guarded->mTextures[guarded->mFrontTextureIndex];
      FUI_ALWAYS_ASSERT(frontSlot.mLastSubmittedFrame);
      return begin.mSequenceNumber > *frontSlot.mLastSubmittedFrame;
    }();
    const auto isNewerThanPending = [&] {
      if (guarded->mPendingTextureIndex.empty()) {
        return true;
      }
      const auto& pendingSlot
        = guarded->mTextures[guarded->mPendingTextureIndex];
      FUI_ALWAYS_ASSERT(pendingSlot.mLastSubmittedFrame);
      return begin.mSequenceNumber > *pendingSlot.mLastSubmittedFrame;
    }();
    if (isNewerThanFront && isNewerThanPending) {
      guarded->mPendingTextureIndex = idx;
    }
    if (guarded->mOwnerWindow) {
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