// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once
#include "Button.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/WidgetlessResultMixin.hpp"
#include "FredEmmott/GUI_detail/immediate_detail.hpp"
#include "ID.hpp"
#include "Result.hpp"

namespace FredEmmott::GUI::Immediate {

}// namespace FredEmmott::GUI::Immediate
namespace FredEmmott::GUI_detail::immediate_detail {
using namespace FredEmmott::GUI;
using namespace FredEmmott::GUI::Immediate;

enum class ContentDialogButton {
  Primary,
  Secondary,
  Close,
};

void ContentDialogButton_AddAccent(ContentDialogButton);

template <ContentDialogButton T>
struct ContentDialogButtonResultMixin {
  template <class Self>
  decltype(auto) Accent(this Self&& self) {
    ContentDialogButton_AddAccent(T);
    return std::forward<Self>(self);
  }
};

}// namespace FredEmmott::GUI_detail::immediate_detail
namespace FredEmmott::GUI::Immediate {

void EndContentDialog();
using ContentDialogResult = Result<
  &EndContentDialog,
  bool,
  GUI_detail::immediate_detail::WidgetlessResultMixin,
  GUI_detail::immediate_detail::ConditionallyScopeableResultMixin>;

ContentDialogResult BeginContentDialog(
  ID id = ID {std::source_location::current()});

ContentDialogResult BeginContentDialog(
  bool* open,
  ID id = ID {std::source_location::current()});

void ContentDialogTitle(std::string_view title);
template <class... Args>
  requires(sizeof...(Args) > 0)
void ContentDialogTitle(std::format_string<Args...> fmt, Args&&... args) {
  ContentDialogTitle(std::format(fmt, std::forward<Args>(args)...));
}

void EndContentDialogButtons();
Result<
  &EndContentDialogButtons,
  void,
  GUI_detail::immediate_detail::WidgetlessResultMixin>
BeginContentDialogButtons();

template <GUI_detail::immediate_detail::ContentDialogButton T>
using ContentDialogButtonResult = Result<
  nullptr,
  bool,
  GUI_detail::immediate_detail::ContentDialogButtonResultMixin<T>,
  GUI_detail::immediate_detail::WidgetlessResultMixin>;

ContentDialogButtonResult<GUI_detail::immediate_detail::ContentDialogButton::Primary>
ContentDialogPrimaryButton(std::string_view label);
ContentDialogButtonResult<GUI_detail::immediate_detail::ContentDialogButton::Secondary>
ContentDialogSecondaryButton(std::string_view label);
ContentDialogButtonResult<GUI_detail::immediate_detail::ContentDialogButton::Close>
ContentDialogCloseButton(std::string_view label = "Close");

}// namespace FredEmmott::GUI::Immediate