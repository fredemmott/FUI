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
    return std::exchange(mWasChanged, false);
  }

 protected:
  EventHandlerResult OnClick(const MouseEvent&) override;

 private:
  bool mWasChanged {false};
};

}// namespace FredEmmott::GUI::Widgets
