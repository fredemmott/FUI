// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "Widget.hpp"

#include <optional>

namespace FredEmmott::GUI::Widgets {

class AppBarButton;
class AppBarToggleButton;

class CommandBar final : public Widget {
 public:
  explicit CommandBar(Window*);
  ~CommandBar() override;

  std::optional<float> GetMaxWidthOverride() const;
  void SetIsCompact(bool value) noexcept {
    mIsCompact = value;
  }
  [[nodiscard]]
  bool IsCompact() const noexcept {
    return mIsCompact;
  }
  void SetIsOverflowOpen(bool);
  void InvokeAppBarButtonIfOverflowActivated(AppBarButton*);
  std::optional<bool> ConsumeAppBarToggleButtonOverflowState(
    AppBarToggleButton*);

 private:
  bool mIsCompact {false};
};

}// namespace FredEmmott::GUI::Widgets
