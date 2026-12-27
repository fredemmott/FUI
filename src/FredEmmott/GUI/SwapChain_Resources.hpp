// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/config.hpp>
#include <array>
#include <atomic>
#include <cstdint>
#include <felly/guarded_data.hpp>
#include <optional>
#include <vector>
#include <wil/resource.h>

#include "SwapChain.hpp"

namespace FredEmmott::GUI {
class Window;

struct SwapChainIndex final {
  static constexpr uint8_t EmptyValue = 0xFF;

  uint8_t mValue {EmptyValue};

  constexpr SwapChainIndex() = default;
  constexpr SwapChainIndex(uint8_t value) : mValue(value) {}

  [[nodiscard]] constexpr bool empty() const noexcept {
    return mValue == EmptyValue;
  }

  operator uint8_t() const noexcept {
    FUI_ASSERT(!this->empty());
    return mValue;
  }

  constexpr bool operator==(const SwapChainIndex&) const = default;
};

struct SwapChain::Resources final {
  struct TextureSlot {
    BasicSize<uint16_t> mSize {};
    std::unique_ptr<ImportedTexture> mTexture;
    std::unique_ptr<ImportedTexture> mImportedTexture;
    wil::unique_handle mFenceHandle;
    std::shared_ptr<ImportedFence> mFence;
    std::unique_ptr<ImportedFence> mDrawFence;
    uint64_t mFenceValue {};
    std::shared_ptr<GPUCompletionFlag> mCompletionFlag;
    std::optional<uint64_t> mLastSubmittedFrame;
    uint64_t mInUseSequenceNumber {};
    bool mInUse {};
  };

  struct TreadmillEntry {
    std::unique_ptr<ImportedTexture> mTexture;
    std::unique_ptr<ImportedTexture> mImportedTexture;
    std::unique_ptr<ImportedFence> mDrawFence;
    std::shared_ptr<ImportedFence> mFence;
    uint64_t mFenceValue {};
    std::shared_ptr<GPUCompletionFlag> mCompletionFlag;
  };

  struct GuardedData {
    Window* mOwnerWindow {};
    std::array<TextureSlot, SwapChainLength> mTextures;
    SwapChainIndex mFrontTextureIndex;
    SwapChainIndex mPendingTextureIndex;
    uint64_t mNextProducerSequenceNumber {};
    std::vector<TreadmillEntry> mTreadmill;
    std::shared_ptr<ImportedTextureFactory> mTextureFactory;
  };

  Resources() = delete;
  ~Resources();
  explicit Resources(GuardedData gd) : mGuarded(std::move(gd)) {}

  felly::guarded_data<GuardedData> mGuarded;

  std::atomic_flag mReady;
};

}// namespace FredEmmott::GUI