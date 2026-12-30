// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "PushID.hpp"

#include "FredEmmott/GUI/Style.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;
namespace {

constexpr LiteralStyleClass MyStyleClass {"id-scope"};
const ImmutableStyle MyStyle {Style().Display(Display::Contents)};

struct PushIDWidget : public Widgets::Widget,
                      ::FredEmmott::GUI_detail::widget_detail::IMetaContainer {
  explicit PushIDWidget(Window* w)
    : Widgets::Widget(w, MyStyleClass, MyStyle) {}
};
}// namespace

void PopID() {
  immediate_detail::EndWidget<Widgets::Widget>();
}

Result<&PopID, void, immediate_detail::WidgetlessResultMixin> PushID(
  const ID id) {
  immediate_detail::BeginWidget<PushIDWidget>(id);
  return {};
}

}// namespace FredEmmott::GUI::Immediate