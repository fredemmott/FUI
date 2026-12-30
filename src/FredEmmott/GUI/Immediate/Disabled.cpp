// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "Disabled.hpp"

#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"
#include "FredEmmott/GUI_detail/immediate_detail.hpp"

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;

namespace {
constexpr LiteralStyleClass MyStyleClass {"disabled-enabled-scope"};
const ImmutableStyle MyStyle {Style().Display(Display::Contents)};

struct DisabledScopeWidget : Widgets::Widget,
                             ::FredEmmott::GUI_detail::widget_detail::IMetaContainer {
  explicit DisabledScopeWidget(Window* w)
    : Widgets::Widget(w, MyStyleClass, MyStyle) {}
};

}// namespace

Result<&EndDisabled, void, immediate_detail::WidgetlessResultMixin>
BeginDisabled(const bool isDisabled, const ID id) {
  using namespace immediate_detail;
  const auto widget = BeginWidget<DisabledScopeWidget>(id);
  widget->SetIsDirectlyDisabled(isDisabled);
  return {};
}

}// namespace FredEmmott::GUI::Immediate