// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "Font.hpp"

#include "Immediate/TextBlock.hpp"
#include "assert.hpp"
#include "FredEmmott/GUI_detail/font_detail.hpp"
#include "FredEmmott/GUI_detail/renderer_detail.hpp"
#include "FredEmmott/GUI_detail/win32_detail.hpp"

#ifdef FUI_ENABLE_SKIA
#include <skia/core/SkFontMgr.h>
#include <skia/core/SkFontTypes.h>
#endif

#ifdef FUI_ENABLE_DIRECT2D
#include <FredEmmott/GUI_detail/direct_write_detail/DirectWriteFontProvider.hpp>
#endif

using namespace FredEmmott::GUI_detail::font_detail;
using namespace FredEmmott::GUI_detail::win32_detail;

namespace FredEmmott::GUI {
namespace renderer_detail = ::FredEmmott::GUI_detail::renderer_detail;

#ifdef FUI_ENABLE_SKIA
Font::Font(const SkFont& font) : mFont(font) {
  if (font == SkFont {}) {
    mFont = std::monostate {};
    return;
  }

  mMetrics = renderer_detail::GetFontMetricsProvider()->GetFontMetrics(*this);
}
#endif

#ifdef FUI_ENABLE_DIRECT2D
Font::Font(const DirectWriteFont& font) : mFont(font) {
  if (font == DirectWriteFont {}) {
    mFont = std::monostate {};
    return;
  }

  mMetrics = renderer_detail::GetFontMetricsProvider()->GetFontMetrics(*this);
}

#endif

Font Font::WithSize(const float pixels) const noexcept {
  if (utility::almost_equal(pixels, mMetrics.mSize)) {
    return *this;
  }
#ifdef FUI_ENABLE_SKIA
  if (const auto it = std::get_if<SkFont>(&mFont)) {
    auto ret = *it;
    ret.setSize(pixels);
    return Font(ret);
  }
#endif
#ifdef FUI_ENABLE_DIRECT2D
  if (const auto it = std::get_if<DirectWriteFont>(&mFont)) {
    return it->WithSize(pixels);
  }
#endif
  if (holds_alternative<std::monostate>(mFont)) {
    return {};
  }
  if constexpr (Config::Debug) {
    __debugbreak();
  }
  std::unreachable();
}

Font Font::WithWeight(const FontWeight weight) const noexcept {
#ifdef FUI_ENABLE_SKIA
  if (const auto it = std::get_if<SkFont>(&mFont)) {
    const auto oldTypeface = it->getTypeface();
    const auto currentStyle = oldTypeface->fontStyle();
    const SkFontStyle newStyle {
      SkiaFontWeight(weight),
      currentStyle.width(),
      currentStyle.slant(),
    };
    SkString familyName;
    oldTypeface->getFamilyName(&familyName);
    const auto newTypeface = SystemFont::GetFontManager()->matchFamilyStyle(
      familyName.c_str(), newStyle);
    return {SkFont {newTypeface, it->getSize()}};
  }
#endif
#ifdef FUI_ENABLE_DIRECT2D
  if (const auto it = std::get_if<DirectWriteFont>(&mFont)) {
    return it->WithWeight(weight);
  }
#endif
  if (holds_alternative<std::monostate>(mFont)) {
    return {};
  }
  std::unreachable();
}

float Font::MeasureTextWidth(const std::string_view text) const noexcept {
  return renderer_detail::GetFontMetricsProvider()->MeasureTextWidth(
    *this, text);
}

}// namespace FredEmmott::GUI

#ifdef FUI_ENABLE_DIRECT2D
namespace FredEmmott::GUI_detail::font_detail {
using namespace FredEmmott::GUI_detail::win32_detail;

DirectWriteFont::DirectWriteFont(
  const std::wstring_view name,
  const DWRITE_FONT_WEIGHT weight,
  const float size)
  : mName(name),
    mWeight(weight),
    mSize(size) {
  FUI_ASSERT(size > std::numeric_limits<float>::epsilon());

  // DirectWriteTextFormat is essentially COM-Wrapped POD; while we might not
  // need it, it's cheap, and creating it eagerly increases the chances of
  // `operator==` taking the pointer-comparison fast path
  CheckHResult(
    direct_write_detail::DirectWriteFontProvider::Get()
      ->mDWriteFactory->CreateTextFormat(
        mName.c_str(),
        nullptr,
        mWeight,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        mSize,
        L"",
        mTextFormat.put()));
}
}// namespace FredEmmott::GUI_detail::font_detail
#endif