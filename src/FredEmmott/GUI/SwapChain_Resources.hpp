// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/config.hpp>
#include <array>
#include <atomic>
#include <felly/guarded_data.hpp>
#include <vector>
#include <wil/resource.h>

#include "SwapChain.hpp"
#include "Widgets/SwapChainPanel.hpp"

namespace FredEmmott::GUI {
struct SwapChain::Resources final {
  using SwapChainPanel = Widgets::SwapChainPanel;

  struct TextureSlot {
    BasicSize<uint16_t> mSize {};
    std::unique_ptr<ImportedTexture> mTexture;
    std::unique_ptr<ImportedTexture> mImportedTexture;
    wil::unique_handle mFenceHandle;
    std::shared_ptr<ImportedFence> mFence;
    std::unique_ptr<ImportedFence> mDrawFence;
    uint64_t mFenceValue {};
    std::shared_ptr<GPUCompletionFlag> mCompletionFlag;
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
    std::optional<SwapChainPanel::Submission> mContent;
    Window* mOwnerWindow {};
    std::array<TextureSlot, SwapChainLength> mTextures;
    std::vector<TreadmillEntry> mTreadmill;
    std::shared_ptr<ImportedTextureFactory> mTextureFactory;
  };

  Resources() = delete;
  ~Resources();
  explicit Resources(GuardedData gd) : mGuarded(std::move(gd)) {}

  felly::guarded_data<GuardedData> mGuarded;

  std::atomic_flag mReady;
  std::atomic<uint64_t> mNextFrameNumber {};
};

}// namespace FredEmmott::GUI