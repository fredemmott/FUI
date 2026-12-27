// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "Widget.hpp"

#include "LabelPosition.hpp"

#include <optional>

namespace FredEmmott::GUI::Widgets {

class AppBarButton;
class AppBarToggleButton;

class CommandBar final : public Widget {
 public:
  explicit CommandBar(Window*);
  ~CommandBar() override;

  std::optional<float> GetMaxWidthOverride() const;
  void SetLabelPosition(LabelPosition);
  [[nodiscard]]
  LabelPosition GetLabelPosition() const noexcept {
    return mLabelPosition;
  }
  void SetIsOverflowOpen(bool);
  void InvokeAppBarButtonIfOverflowActivated(AppBarButton*);
  std::optional<bool> ConsumeAppBarToggleButtonOverflowState(
    AppBarToggleButton*);

 private:
  LabelPosition mLabelPosition {LabelPosition::Bottom};
};

}// namespace FredEmmott::GUI::Widgets
