// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "CommandBarSecondaryItemsButton.hpp"

#include "FredEmmott/GUI/Widgets/PopupWindow.hpp"

namespace FredEmmott::GUI::Widgets {

CommandBarSecondaryItemsButton::CommandBarSecondaryItemsButton(
  Window* const window)
  : AppBarButton(window) {
  SetGlyph("\ue712");
  SetLabel("More");
}

CommandBarSecondaryItemsButton::~CommandBarSecondaryItemsButton() {
  if (mIsMenuOpen) {
    PopupWindow::CloseForAnchor(this);
  }
}

void CommandBarSecondaryItemsButton::SetMenuOpen(const bool value) noexcept {
  mIsMenuOpen = value;
}

void CommandBarSecondaryItemsButton::OnPopupClosed() {
  mIsMenuOpen = false;
}

}// namespace FredEmmott::GUI::Widgets
