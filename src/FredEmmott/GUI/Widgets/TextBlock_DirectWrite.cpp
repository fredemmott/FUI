// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include <Windows.h>
#include <Yoga.h>

#include <print>

#include "FredEmmott/GUI_detail/direct_write_detail/DirectWriteFontProvider.hpp"
#include "FredEmmott/GUI_detail/win32_detail.hpp"
#include "TextBlock.hpp"

using namespace FredEmmott::utility;
using namespace FredEmmott::GUI_detail::font_detail;
using namespace FredEmmott::GUI_detail::win32_detail;
using namespace FredEmmott::GUI_detail::direct_write_detail;

namespace FredEmmott::GUI::Widgets {
YGSize TextBlock::MeasureWithDirectWrite(
  float width,
  [[maybe_unused]] YGMeasureMode widthMode,
  float height,
  [[maybe_unused]] YGMeasureMode heightMode) {
  const auto layout = mDirectWriteTextLayout.get();

  if (std::isnan(width)) {
    width = std::numeric_limits<float>::infinity();
  }
  CheckHResult(layout->SetMaxWidth(width));

  if (std::isnan(height)) {
    height = std::numeric_limits<float>::infinity();
  }
  CheckHResult(layout->SetMaxHeight(height));

  DWRITE_TEXT_METRICS metrics {};
  CheckHResult(layout->GetMetrics(&metrics));
  return {
    std::ceil(metrics.width),
    std::ceil(metrics.height),
  };
}

void TextBlock::UpdateDirectWriteTextLayout() {
  mDirectWriteTextLayout.reset();
  const auto dwrite = DirectWriteFontProvider::Get()->mDWriteFactory.get();
  const auto wideText = Utf8ToWide(mText);
  CheckHResult(dwrite->CreateTextLayout(
    wideText.data(),
    wideText.size(),
    mFont.as<DirectWriteFont>().GetTextFormat(),
    std::numeric_limits<FLOAT>::infinity(),
    std::numeric_limits<FLOAT>::infinity(),
    mDirectWriteTextLayout.put()));
  auto alignment = DWRITE_TEXT_ALIGNMENT_LEADING;
  switch (mTextAlign) {
    case TextAlign::Left:
      alignment = DWRITE_TEXT_ALIGNMENT_LEADING;
      break;
    case TextAlign::Center:
      alignment = DWRITE_TEXT_ALIGNMENT_CENTER;
      break;
    case TextAlign::Right:
      alignment = DWRITE_TEXT_ALIGNMENT_TRAILING;
      break;
  }
  CheckHResult(mDirectWriteTextLayout->SetTextAlignment(alignment));
  YGNodeMarkDirty(this->GetLayoutNode());
}

void TextBlock::PaintOwnContent(
  Renderer* renderer,
  ID2D1RenderTarget* rt,
  const Rect& rect,
  const Style& style) const {
  CheckHResult(mDirectWriteTextLayout->SetMaxWidth(rect.GetWidth()));
  rt->DrawTextLayout(
    {rect.GetLeft(), rect.GetTop()},
    mDirectWriteTextLayout.get(),
    style.Color().value().as<ID2D1Brush*>(renderer, rect),
    D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
}

}// namespace FredEmmott::GUI::Widgets