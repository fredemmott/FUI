// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "FontIcon.hpp"

#include "FredEmmott/GUI/StaticTheme/Generic.hpp"
#include "FredEmmott/GUI/Widgets/Label.hpp"
#include "FredEmmott/GUI/assert.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"

using namespace FredEmmott::GUI::StaticTheme::Generic;

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;

namespace {

constexpr LiteralStyleClass StackedFontIconStyleClass {"FontIcon/Stacked"};
constexpr auto FontIconStyleClass = LiteralStyleClass {"FontIcon"};

Style MakeFontIconStyle(const FontIconSize size) {
  const auto font = ResolveGlyphFont(size);
  const auto width = font.GetMetrics().mSize;
  FUI_ASSERT(width == font.MeasureTextWidth("\ue700"));
  return Style().Font(font).Width(width).Height(width).And(
    StackedFontIconStyleClass, Style().Left(-width));
}

const ImmutableStyle& FontIconStyle() {
  static ImmutableStyle ret {
    Style()
      .AlignSelf(Align::FlexStart)
      .Position(PositionType::Relative)
      .And(CaptionTextBlockClass, MakeFontIconStyle(FontIconSize::Caption))
      .And(BodyTextBlockClass, MakeFontIconStyle(FontIconSize::Body))
      .And(
        BodyStrongTextBlockClass, MakeFontIconStyle(FontIconSize::BodyStrong))
      .And(SubtitleTextBlockClass, MakeFontIconStyle(FontIconSize::Subtitle))
      .And(TitleTextBlockClass, MakeFontIconStyle(FontIconSize::Title))
      .And(
        TitleLargeTextBlockClass, MakeFontIconStyle(FontIconSize::TitleLarge))
      .And(DisplayTextBlockClass, MakeFontIconStyle(FontIconSize::Display)),
  };
  return ret;
}

StyleClass GetStyleClass(const FontIconSize size) {
  using enum FontIconSize;
  switch (size) {
    case Caption:
      return CaptionTextBlockClass;
    case Body:
      return BodyTextBlockClass;
    case BodyStrong:
      return BodyStrongTextBlockClass;
    case Subtitle:
      return SubtitleTextBlockClass;
    case Title:
      return TitleTextBlockClass;
    case TitleLarge:
      return TitleLargeTextBlockClass;
    case Display:
      return DisplayTextBlockClass;
    default:
      std::unreachable();
  }
}

}// namespace

FontIconResult
FontIcon(const std::string_view glyph, const FontIconSize size, const ID id) {
  const auto label = immediate_detail::ChildlessWidget<Widgets::Label>(
    id,
    FontIconStyleClass,
    FontIconStyle(),
    StyleClasses {GetStyleClass(size)});
  label->SetText(glyph);
  return {label};
}

FontIconResult FontIcon(
  std::initializer_list<FontIconStackedGlyph> glyphs,
  const FontIconSize size,
  const ID id) {
  const auto ret = immediate_detail::BeginWidget<Widgets::Widget>(
    id, LiteralStyleClass {"font-icon"}, ImmutableStyle {});
  std::size_t count = 0;

  bool first = true;
  for (auto&& [glyph, style]: glyphs) {
    FontIcon(glyph, size, ID {count++});
    const auto widget = immediate_detail::GetCurrentNode();
    if (!std::exchange(first, false)) {
      widget->AddStyleClass(StackedFontIconStyleClass);
    }
    widget->SetMutableStyles(style);
  }

  immediate_detail::EndWidget<Widgets::Widget>();
  return {ret};
}

}// namespace FredEmmott::GUI::Immediate

void FredEmmott::GUI_detail::immediate_detail::FontIconResultMixin::SetSize(
  Widget* const w,
  const SystemFont::Usage size) {
  using namespace FredEmmott::GUI::Immediate;
  using enum SystemFont::Usage;

  w->ToggleStyleClass(CaptionTextBlockClass, size == Caption);
  w->ToggleStyleClass(BodyTextBlockClass, size == Body);
  w->ToggleStyleClass(BodyStrongTextBlockClass, size == BodyStrong);
  w->ToggleStyleClass(SubtitleTextBlockClass, size == Subtitle);
  w->ToggleStyleClass(TitleTextBlockClass, size == Title);
  w->ToggleStyleClass(TitleLargeTextBlockClass, size == TitleLarge);
  w->ToggleStyleClass(DisplayTextBlockClass, size == Display);
}