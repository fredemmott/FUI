// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

namespace FredEmmott::GUI::Widgets {

class PopupAnchor {
 public:
  virtual ~PopupAnchor() = default;

  virtual void OnPopupClosed() {}
};

}// namespace FredEmmott::GUI::Widgets
