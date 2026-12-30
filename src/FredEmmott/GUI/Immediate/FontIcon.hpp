// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Style.hpp>
#include <FredEmmott/GUI/SystemFont.hpp>

#include "FredEmmott/GUI_detail/immediate_detail/CaptionResultMixin.hpp"
#include "ID.hpp"
#include "Result.hpp"

namespace FredEmmott::GUI_detail::immediate_detail {

struct FontIconResultMixin : CaptionResultMixin {
  using CaptionResultMixin::Caption;

  template <class Self>
  decltype(auto) Caption(this Self&& self) {
    SetSize(widget_from_result(self), SystemFont::Caption);
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) Body(this Self&& self) {
    SetSize(widget_from_result(self), SystemFont::Body);
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) BodyStrong(this Self&& self) {
    SetSize(widget_from_result(self), SystemFont::BodyStrong);
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) Subtitle(this Self&& self) {
    SetSize(widget_from_result(self), SystemFont::Subtitle);
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) Title(this Self&& self) {
    SetSize(widget_from_result(self), SystemFont::Title);
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) TitleLarge(this Self&& self) {
    SetSize(widget_from_result(self), SystemFont::TitleLarge);
    return std::forward<Self>(self);
  }

  template <class Self>
  decltype(auto) Display(this Self&& self) {
    SetSize(widget_from_result(self), SystemFont::Display);
    return std::forward<Self>(self);
  }

 private:
  static void SetSize(Widget* w, SystemFont::Usage size);
};

}// namespace FredEmmott::GUI_detail::immediate_detail

namespace FredEmmott::GUI::Immediate {

using FontIconSize = SystemFont::Usage;

using FontIconResult
  = Result<
    nullptr,
    void,
    GUI_detail::immediate_detail::FontIconResultMixin>;

FontIconResult FontIcon(
  std::string_view glyph,
  FontIconSize size = FontIconSize::Body,
  ID id = ID {std::source_location::current()});

struct FontIconStackedGlyph {
  std::string_view mGlyph;
  Style mStyle;
};

FontIconResult FontIcon(
  std::initializer_list<FontIconStackedGlyph> glyph,
  FontIconSize size = FontIconSize::Body,
  ID id = ID {std::source_location::current()});

}// namespace FredEmmott::GUI::Immediate