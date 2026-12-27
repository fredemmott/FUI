// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "Renderer.hpp"
#include "Size.hpp"

namespace FredEmmott::GUI {

namespace Widgets {
class SwapChainPanel;
}

class SwapChain final {
 private:
  friend class Widgets::SwapChainPanel;
  struct Resources;

  std::weak_ptr<Resources> mWeak;
  std::shared_ptr<Resources> mStrong;

 public:
  // Public to allow correctly sizing caches of HANDLE -> API-specific resource
  static constexpr auto SwapChainLength = 3;

  struct BeginFrameInfo {
    uint64_t mSequenceNumber {};
    BasicSize<uint16_t> mTextureSize {};

    bool mIsNewTexture {};

    HANDLE mTexture {};
  };

  struct EndFrameInfo {
    HANDLE mFence {};
    uint64_t mFenceValue {};
  };

  constexpr SwapChain() = default;
  explicit SwapChain(std::weak_ptr<Resources> weak) : mWeak(std::move(weak)) {}
  SwapChain(const SwapChain&) = default;
  SwapChain(SwapChain&&) = default;
  SwapChain& operator=(const SwapChain&) = default;
  SwapChain& operator=(SwapChain&&) = default;
  ~SwapChain();

  /// Begin a frame with the desired texture size in physical pixels.
  /// Returns no frame for an empty size, an unavailable swapchain, or when no
  /// writable texture is available.
  [[nodiscard]]
  std::optional<BeginFrameInfo> BeginFrame(BasicSize<uint16_t> size);
  void EndFrame(const BeginFrameInfo&, const EndFrameInfo&);

  bool operator==(const SwapChain& other) const noexcept {
    // TODO (C++26): owner_equal
    return (!mWeak.owner_before(other.mWeak))
      && (!other.mWeak.owner_before(mWeak));
  }

  /// It may be more efficient to just call `BeginFrame()` and test the result
  explicit /* TODO (C++26): constexpr */ operator bool() const noexcept {
    return !mWeak.expired();
  }
};

}// namespace FredEmmott::GUI
