// Copyright 2026 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include "Widget.hpp"

namespace FredEmmott::GUI::Widgets {

class Label;

class Expander final : public Widget {
 public:
  explicit Expander(Window*);
  ~Expander() override;

  void SetIsExpanded(bool);
  void Toggle();

  [[nodiscard]] bool IsExpanded() const noexcept {
    return mIsExpanded;
  }

  [[nodiscard]] Widget* GetHeader() const noexcept {
    return mHeader;
  }

  [[nodiscard]] Widget* GetHeaderRoot() const noexcept {
    return mHeaderRoot;
  }

  [[nodiscard]] Widget* GetContentRoot() const noexcept {
    return mContentRoot;
  }

 private:
  Widget* mHeader {};
  Widget* mHeaderRoot {};
  Widget* mChevron {};
  Label* mChevronGlyph {};
  Widget* mContentRoot {};
  bool mIsExpanded {};
};

}// namespace FredEmmott::GUI::Widgets
