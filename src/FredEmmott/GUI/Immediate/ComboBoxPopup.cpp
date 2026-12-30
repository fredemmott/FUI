// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#include "ComboBoxPopup.hpp"

#include "ComboBox.hpp"
#include "FredEmmott/GUI/StaticTheme/ComboBox.hpp"
#include "FredEmmott/GUI/StaticTheme/Common.hpp"
#include "FredEmmott/GUI/Widgets/ComboBoxItem.hpp"
#include "FredEmmott/GUI/Widgets/Focusable.hpp"
#include "FredEmmott/GUI/Widgets/PopupWindow.hpp"
#include "FredEmmott/GUI/Windows/Win32Window.hpp"
#include "FredEmmott/GUI_detail/immediate_detail/Widget.hpp"
#include "PopupWindow.hpp"

namespace FredEmmott::GUI::Immediate {
namespace immediate_detail = ::FredEmmott::GUI_detail::immediate_detail;
using namespace immediate_detail;
using Widgets::ComboBoxItem;

namespace {
auto& OuterStyles() {
  using namespace StaticTheme::Common;
  using namespace StaticTheme::ComboBox;
  static const ImmutableStyle ret {
    Style()
      .BackgroundColor(ComboBoxDropDownBackground)
      .BorderColor(ComboBoxDropDownBorderBrush)
      .BorderRadius(OverlayCornerRadius)
      .BorderWidth(ComboBoxDropdownBorderThickness)
      .MinWidth(ComboBoxPopupThemeMinWidth)
      .Padding(ComboBoxDropdownBorderPadding),
  };
  return ret;
}
auto& InnerStyles() {
  using namespace StaticTheme::Common;
  using namespace StaticTheme::ComboBox;
  static const ImmutableStyle ret {
    Style()
      .BorderRadius(OverlayCornerRadius)
      .Color(ComboBoxDropDownForeground)
      .FlexDirection(FlexDirection::Column)
      .FlexGrow(1.0)
      .Gap(0.0)
      .Margin(ComboBoxDropdownContentMargin)
      .MinWidth(ComboBoxPopupThemeMinWidth),
  };
  return ret;
}

class ComboBoxList final : public Widgets::Widget,
                           public Widgets::ISelectionContainer {
 public:
  explicit ComboBoxList(Window* const window)
    : Widget(window, LiteralStyleClass {"ComboBox/List"}, InnerStyles(), {}),
      ISelectionContainer(this) {}
  ~ComboBoxList() override = default;

  std::vector<Widgets::ISelectionItem*> GetSelectionItems()
    const noexcept override {
    return GetLogicalChildren()
      | std::views::transform(&CastToSelectionItem<ComboBoxItem>)
      | std::ranges::to<std::vector>();
  }
};
}// namespace

ComboBoxPopupResult BeginComboBoxPopup(bool* open, const ID id) {
  if (!(open && *open)) {
    return false;
  }
  *open = BeginComboBoxPopup(id);
  return *open;
}

ComboBoxPopupResult BeginComboBoxPopup(const ID id) {
  using namespace StaticTheme::Common;
  using namespace StaticTheme::ComboBox;
  auto button = GetCurrentNode();
  if (!BeginBasicPopupWindow(id)) {
    return false;
  }

  const auto width = button->GetSize().mWidth + 8;

  BeginWidget<Widget>(
    ID {0}, LiteralStyleClass {"ComboBox/Popup"}, OuterStyles());
  BeginWidget<ComboBoxList>(ID {0})->SetMutableStyles(
    Style().MinWidth(std::max(width, ComboBoxPopupThemeMinWidth)));
  return true;
}

void EndComboBoxPopup() {
  EndWidget<ComboBoxList>();
  EndWidget();
  EndBasicPopupWindow();
}

}// namespace FredEmmott::GUI::Immediate