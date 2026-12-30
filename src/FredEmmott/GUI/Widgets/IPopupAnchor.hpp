// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

namespace FredEmmott::GUI::Widgets {

class IPopupAnchor {
 public:
  virtual ~IPopupAnchor() = default;

  virtual void OnPopupClosed() {}
};

}// namespace FredEmmott::GUI::Widgets
