// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once
#include <FredEmmott/GUI_detail/renderer_detail.hpp>

#include "FredEmmott/GUI/assert.hpp"
#include "FredEmmott/GUI_detail/win32_detail.hpp"

namespace FredEmmott::GUI_detail::direct_write_detail {
using namespace FredEmmott::GUI;
struct DirectWriteFontProvider final
  : ::FredEmmott::GUI_detail::renderer_detail::FontMetricsProvider {
  DirectWriteFontProvider() = delete;
  DirectWriteFontProvider(wil::com_ptr<IDWriteFactory> dWriteFactory)
    : mDWriteFactory(std::move(dWriteFactory)) {
    ::FredEmmott::GUI_detail::win32_detail::CheckHResult(
      mDWriteFactory->GetSystemFontCollection(
      mSystemFontCollection.put(), FALSE));
  }

  ~DirectWriteFontProvider() override = default;

  float MeasureTextWidth(const Font& font, const std::string_view text)
    const override;

  Font::Metrics GetFontMetrics(const Font& font) const override;

  wil::com_ptr<IDWriteFactory> mDWriteFactory;
  wil::com_ptr<IDWriteFontCollection> mSystemFontCollection;

  static DirectWriteFontProvider* Get() {
    using namespace ::FredEmmott::GUI_detail::renderer_detail;
    FUI_ASSERT(GetRenderAPI() == RenderAPI::Direct2D);
    if constexpr (Config::Debug) {
      return dynamic_cast<DirectWriteFontProvider*>(GetFontMetricsProvider());
    } else {
      return static_cast<DirectWriteFontProvider*>(GetFontMetricsProvider());
    }
  }
};
}// namespace FredEmmott::GUI_detail::direct_write_detail
