// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT

#include "AppBarButton.hpp"

#include <FredEmmott/GUI/Widgets/PopupWindow.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/Widget.hpp>

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;

MenuFlyoutResult BeginAppBarFlyoutButton(
  const std::string_view glyph,
  const std::string_view label,
  const ID id) {
  const auto button
    = immediate_detail::ChildlessWidget<Widgets::AppBarButton>(id);
  button->SetGlyph(glyph);
  button->SetLabel(label);

  auto isOpen = Widgets::PopupWindow::IsOpenForAnchor(button);
  if (button->ConsumeWasActivated()) {
    isOpen = !isOpen;
  }

  const auto popupID = ID {"AppBarFlyoutButtonPopup"}.Mixin(id);
  return BeginMenuFlyout(&isOpen, popupID);
}

inline void EndAppBarFlyoutButton() {
  EndMenuFlyout();
}

}// namespace FredEmmott::GUI::Immediate