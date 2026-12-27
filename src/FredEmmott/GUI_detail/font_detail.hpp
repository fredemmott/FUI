// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <cmath>
#include <limits>

#include "FredEmmott/GUI/FontWeight.hpp"

#ifdef FUI_ENABLE_SKIA
#include <skia/core/SkFontStyle.h>
#endif
#ifdef FUI_ENABLE_DIRECT2D
#include <dwrite.h>
#include <wil/com.h>

#include <string>
#endif

namespace FredEmmott::GUI_detail::font_detail {
using namespace FredEmmott::GUI;
// Win32: this is the same as USER_DEFAULT_SCREEN_DPI
static constexpr auto BaselineDPI = 96;

#ifdef FUI_ENABLE_SKIA
constexpr SkFontStyle::Weight SkiaFontWeight(const FontWeight v) {
  using enum FontWeight;
  switch (v) {
    case Normal:
      return SkFontStyle::kNormal_Weight;
    case SemiBold:
      return SkFontStyle::kSemiBold_Weight;
  }
  std::unreachable();
}
#endif

#ifdef FUI_ENABLE_DIRECT2D
constexpr DWRITE_FONT_WEIGHT DirectWriteFontWeight(const FontWeight v) {
  using enum FontWeight;
  switch (v) {
    case Normal:
      return DWRITE_FONT_WEIGHT_NORMAL;
    case SemiBold:
      return DWRITE_FONT_WEIGHT_SEMI_BOLD;
  }
  std::unreachable();
}

struct DirectWriteFont {
  DirectWriteFont() = default;

  DirectWriteFont(
    std::wstring_view name,
    DWRITE_FONT_WEIGHT weight,
    float size);

  DirectWriteFont(
    const std::wstring_view name,
    const FontWeight weight,
    const float size)
    : DirectWriteFont(name, DirectWriteFontWeight(weight), size) {}

  const wchar_t* GetNameCStr() const noexcept {
    return mName.c_str();
  }

  float GetSize() const noexcept {
    return mSize;
  }

  explicit operator bool() const noexcept {
    return static_cast<bool>(mTextFormat);
  }

  bool operator==(const DirectWriteFont& other) const noexcept {
    // Cheap checks first

    if (mTextFormat == other.mTextFormat) {
      return true;
    }

    if (
      static_cast<bool>(mTextFormat) != static_cast<bool>(other.mTextFormat)) {
      return false;
    }

    return mWeight == other.mWeight && mSize == other.mSize
      && mName == other.mName;
  }

  [[nodiscard]]
  DirectWriteFont WithSize(const float size) const noexcept {
    return {mName, mWeight, size};
  }

  [[nodiscard]]
  DirectWriteFont WithWeight(const DWRITE_FONT_WEIGHT weight) const noexcept {
    return {mName, weight, mSize};
  }

  [[nodiscard]]
  DirectWriteFont WithWeight(const FontWeight weight) const noexcept {
    return WithWeight(DirectWriteFontWeight(weight));
  }

  [[nodiscard]]
  IDWriteTextFormat* GetTextFormat() const {
    return mTextFormat.get();
  }

 private:
  std::wstring mName;
  DWRITE_FONT_WEIGHT mWeight {DWRITE_FONT_WEIGHT_NORMAL};
  float mSize {};

  wil::com_ptr<IDWriteTextFormat> mTextFormat;
};
#endif

}// namespace FredEmmott::GUI_detail::font_detail

namespace FredEmmott::GUI {
using namespace ::FredEmmott::GUI_detail;
}
