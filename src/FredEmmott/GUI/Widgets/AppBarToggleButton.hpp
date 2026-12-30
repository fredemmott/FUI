// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "AppBarButton.hpp"
#include "Focusable.hpp"

namespace FredEmmott::GUI::Widgets {

class AppBarToggleButton final : public AppBarButton, public IToggleable {
 public:
  explicit AppBarToggleButton(Window*);
  ~AppBarToggleButton() override;

  [[nodiscard]]
  bool IsOn() const noexcept;
  void SetIsOn(bool) noexcept;

  void Toggle() override;
  void Invoke() override;

  [[nodiscard]]
  bool ConsumeWasChanged() noexcept {
    const auto ret = mWasChanged;
    mWasChanged = false;
    return ret;
  }

 private:
  bool mWasChanged {};
};

}// namespace FredEmmott::GUI::Widgets
