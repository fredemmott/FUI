// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "DirectWriteFontProvider.hpp"

#include <FredEmmott/GUI_detail/win32_detail.hpp>

namespace FredEmmott::GUI_detail::direct_write_detail {
namespace renderer_detail = ::FredEmmott::GUI_detail::renderer_detail;
namespace win32_detail = ::FredEmmott::GUI_detail::win32_detail;
using namespace win32_detail;

float DirectWriteFontProvider::MeasureTextWidth(
  const Font& font,
  const std::string_view text) const {
  using namespace font_detail;
  if (text.empty()) {
    return 0.0f;
  }
  if (!font) [[unlikely]] {
    return std::numeric_limits<float>::quiet_NaN();
  }
  const auto wideText = win32_detail::Utf8ToWide(text);

  const auto props = font.as<DirectWriteFont>();

  wil::com_ptr<IDWriteTextLayout> textLayout;
  const HRESULT hr = mDWriteFactory->CreateTextLayout(
    wideText.c_str(),
    static_cast<UINT32>(wideText.length()),
    props.GetTextFormat(),
    // Use a large width to ensure text is not wrapped
    FLT_MAX,
    // Height doesn't matter for width measurement
    FLT_MAX,
    textLayout.put());

  if (FAILED(hr)) {
    return 0.0f;
  }

  DWRITE_TEXT_METRICS metrics {};
  if (FAILED(textLayout->GetMetrics(&metrics))) {
    return 0.f;
  }

  return metrics.widthIncludingTrailingWhitespace;
}

Font::Metrics DirectWriteFontProvider::GetFontMetrics(const Font& font) const {
  using namespace font_detail;
  const auto props = font.as<DirectWriteFont>();

  // Get the font collection from the text format
  wil::com_ptr<IDWriteFontCollection> fontCollection;
  const auto textFormat = props.GetTextFormat();
  CheckHResult(textFormat->GetFontCollection(fontCollection.put()));

  // Find the font family
  UINT32 familyIndex;
  BOOL exists;
  win32_detail::CheckHResult(
    fontCollection->FindFamilyName(props.GetNameCStr(), &familyIndex, &exists));
  if (!exists) {
    return {};
  }

  // Get the font family
  wil::com_ptr<IDWriteFontFamily> fontFamily;
  CheckHResult(fontCollection->GetFontFamily(familyIndex, fontFamily.put()));

  // Get a font from the family that matches weight, style, etc.
  wil::com_ptr<IDWriteFont> dwriteFont;
  const DWRITE_FONT_WEIGHT weight = textFormat->GetFontWeight();
  const DWRITE_FONT_STYLE style = textFormat->GetFontStyle();
  const DWRITE_FONT_STRETCH stretch = textFormat->GetFontStretch();

  CheckHResult(
    fontFamily->GetFirstMatchingFont(weight, stretch, style, dwriteFont.put()));

  // Get font metrics
  DWRITE_FONT_METRICS fontMetrics {};
  dwriteFont->GetMetrics(&fontMetrics);

  const float fontSize = textFormat->GetFontSize();
  const float designUnitsToPixels = (fontSize / fontMetrics.designUnitsPerEm);

  const float ascent = fontMetrics.ascent * designUnitsToPixels;
  const float descent = fontMetrics.descent * designUnitsToPixels;
  const float lineGap = fontMetrics.lineGap * designUnitsToPixels;

  return Font::Metrics {
    .mSize = props.GetSize(),
    .mLineSpacing = ascent + descent + lineGap,
    .mAscent = -ascent,
    .mDescent = descent,
  };
}
}// namespace FredEmmott::GUI_detail::direct_write_detail