// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/SwapChain.hpp>
#include <functional>

#include "Widget.hpp"

struct ID3D11Device3;
struct ID3D12Device;

namespace FredEmmott::GUI::Widgets {

class SwapChainPanel final : public Widget {
 public:
  explicit SwapChainPanel(Window*);
  ~SwapChainPanel() override;

  SwapChain GetSwapChain() const noexcept;
  using FrameCallback = std::function<void(SwapChain, BasicSize<uint16_t>)>;
  void SetFrameCallback(FrameCallback callback);

 protected:
  void PaintOwnContent(Renderer*, const Rect&, const Style&) const override;

 private:
  friend class ::FredEmmott::GUI::SwapChain;
  using Resources = SwapChain::Resources;
  struct Submission {
    size_t mTextureIndex {};
  };

  std::shared_ptr<Resources> mResources;
  FrameCallback mFrameCallback;

  void Init(Renderer* renderer);

#ifdef FUI_ENABLE_DIRECT2D
  [[nodiscard]]
  bool InitD3D11(Renderer*);
#endif
#ifdef FUI_ENABLE_SKIA
  [[nodiscard]]
  bool InitSkia(Renderer*);
#endif
};

}// namespace FredEmmott::GUI::Widgets