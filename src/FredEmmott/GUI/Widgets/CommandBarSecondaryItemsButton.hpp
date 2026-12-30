// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "AppBarButton.hpp"
#include "IPopupAnchor.hpp"

namespace FredEmmott::GUI::Widgets {

class CommandBarSecondaryItemsButton final : public AppBarButton, public IPopupAnchor {
 public:
  explicit CommandBarSecondaryItemsButton(Window*);
  ~CommandBarSecondaryItemsButton() override;

  [[nodiscard]]
  bool IsMenuOpen() const noexcept {
    return mIsMenuOpen;
  }
  void SetMenuOpen(bool) noexcept;
  void OnPopupClosed() override;

 private:
  bool mIsMenuOpen {};
};

}// namespace FredEmmott::GUI::Widgets
