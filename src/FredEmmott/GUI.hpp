// Copyright 2024 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/AppBarButton.hpp>
#include <FredEmmott/GUI/Immediate/AppBarSeparator.hpp>
#include <FredEmmott/GUI/Immediate/AppBarToggleButton.hpp>
#include <FredEmmott/GUI/Immediate/Button.hpp>
#include <FredEmmott/GUI/Immediate/ButtonBase.hpp>
#include <FredEmmott/GUI/Immediate/Card.hpp>
#include <FredEmmott/GUI/Immediate/CheckBox.hpp>
#include <FredEmmott/GUI/Immediate/ComboBox.hpp>
#include <FredEmmott/GUI/Immediate/ComboBoxButton.hpp>
#include <FredEmmott/GUI/Immediate/ComboBoxItem.hpp>
#include <FredEmmott/GUI/Immediate/ComboBoxPopup.hpp>
#include <FredEmmott/GUI/Immediate/CommandBar.hpp>
#include <FredEmmott/GUI/Immediate/ContentDialog.hpp>
#include <FredEmmott/GUI/Immediate/Disabled.hpp>
#include <FredEmmott/GUI/Immediate/Expander.hpp>
#include <FredEmmott/GUI/Immediate/FontIcon.hpp>
#include <FredEmmott/GUI/Immediate/GPUTexture.hpp>
#include <FredEmmott/GUI/Immediate/HyperlinkButton.hpp>
#include <FredEmmott/GUI/Immediate/Label.hpp>
#include <FredEmmott/GUI/Immediate/MenuFlyout.hpp>
#include <FredEmmott/GUI/Immediate/NavigationView.hpp>
#include <FredEmmott/GUI/Immediate/NumberBox.hpp>
#include <FredEmmott/GUI/Immediate/PopupWindow.hpp>
#include <FredEmmott/GUI/Immediate/ProgressRing.hpp>
#include <FredEmmott/GUI/Immediate/PushID.hpp>
#include <FredEmmott/GUI/Immediate/RadioButton.hpp>
#include <FredEmmott/GUI/Immediate/RadioButtons.hpp>
#include <FredEmmott/GUI/Immediate/ListView.hpp>
#include <FredEmmott/GUI/Immediate/ResizeToFit.hpp>
#include <FredEmmott/GUI/Immediate/ScrollView.hpp>
#include <FredEmmott/GUI/Immediate/Slider.hpp>
#include <FredEmmott/GUI/Immediate/StackPanel.hpp>
#include <FredEmmott/GUI/Immediate/SwapChainPanel.hpp>
#include <FredEmmott/GUI/Immediate/TextBlock.hpp>
#include <FredEmmott/GUI/Immediate/TextBox.hpp>
#include <FredEmmott/GUI/Immediate/TitleBar.hpp>
#include <FredEmmott/GUI/Immediate/ToggleSwitch.hpp>
#include <FredEmmott/GUI/Immediate/ToolTip.hpp>
#include <FredEmmott/GUI/Immediate/WasActivated.hpp>
#include <FredEmmott/GUI/Window.hpp>
#include <FredEmmott/GUI_detail/renderer_detail.hpp>
#include <string_view>

#if __has_include(<FredEmmott/GUI/Windows/Win32Window.hpp>)
#include <FredEmmott/GUI/Windows/Win32Window.hpp>
#endif

namespace FredEmmott::GUI {

/** Human-readable description for debugging.
 *
 * If your code requires a specific backend, use:
 * - `skia_renderer_cast()`
 * - `direct2d_renderer_cast()`
 */
inline std::string_view GetBackendDescription() {
  return GUI_detail::renderer_detail::GetRenderAPIDetails();
}

}// namespace FredEmmott::GUI