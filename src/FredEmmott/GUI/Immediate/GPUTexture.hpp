// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "Button.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/CaptionResultMixin.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/ToolTipResultMixin.hpp"
#include "Result.hpp"

namespace FredEmmott::GUI::Immediate {

using GPUTextureResult = Result<
  nullptr,
  void,
  GUI_detail::immediate_detail::CaptionResultMixin,
  GUI_detail::immediate_detail::ToolTipResultMixin>;

GPUTextureResult GPUTexture(
  ImportedTexture::HandleKind,
  HANDLE texture,
  HANDLE fence,
  uint64_t fenceValue,
  const Rect& sourceRect,
  const std::optional<Rect>& destRect = std::nullopt,
  ID id = ID {std::source_location::current()});

}// namespace FredEmmott::GUI::Immediate