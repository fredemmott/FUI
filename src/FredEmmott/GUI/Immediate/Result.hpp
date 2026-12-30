// Copyright 2025 Fred Emmott<fred @fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <FredEmmott/GUI/Immediate/ID.hpp>
#include <FredEmmott/GUI/Style.hpp>
#include <FredEmmott/GUI/Widgets/Widget.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/EnableDisableResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/ScopeableResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/StyledResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/InternalWidgetResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/ValueResultMixin.hpp>
#include <FredEmmott/GUI_detail/immediate_detail/widget_from_result.hpp>

namespace FredEmmott::GUI::Immediate {
template <void (*TEndWidget)() = nullptr, class TValue = void, class... TMixins>
class Result final
  : public GUI_detail::immediate_detail::StyledResultMixin<TMixins...>,
    public GUI_detail::immediate_detail::ValueResultMixin<TValue>,
    public GUI_detail::immediate_detail::EnableDisableResultMixin,
    public GUI_detail::immediate_detail::
      ScopeableResultMixin<TEndWidget, TValue, TMixins...>,
    public TMixins... {
 public:
  using value_type = TValue;
  template <class... TExtraMixins>
  using extended_type = Result<TEndWidget, TValue, TMixins..., TExtraMixins...>;
  using type = extended_type<>;

  static constexpr bool ExposesWidget
    = !(std::same_as<
          GUI_detail::immediate_detail::WidgetlessResultMixin,
          TMixins> || ...);
  static constexpr bool HasValue = !std::is_void_v<TValue>;
  static constexpr bool HasWidget
    = ExposesWidget
   || (std::derived_from<
         TMixins,
          GUI_detail::immediate_detail::InternalWidgetResultMixin>
       || ...);

  template <void (*)(), class, class...>
  friend class Result;
  friend struct GUI_detail::immediate_detail::EnableDisableResultMixin;
  friend struct GUI_detail::immediate_detail::ValueResultMixin<TValue>;
  friend std::conditional_t<
    ExposesWidget, GUI_detail::immediate_detail::widget_from_result_t, void>;

  Result() = delete;

  constexpr Result()
    requires(!HasValue && !HasWidget)
  = default;

  template <std::convertible_to<TValue> T>
    requires(HasValue && !HasWidget)
  constexpr Result(T&& value) {
    this->mValue = std::forward<T>(value);
  }

  constexpr Result(Widgets::Widget* widget)
    requires(ExposesWidget && !HasValue)
    : mWidget(widget) {};

  constexpr Result(Widgets::Widget* enableDisableTarget)
    requires(HasWidget && !ExposesWidget && !HasValue)
    : mWidget(enableDisableTarget) {};

  template <std::convertible_to<TValue> T>
    requires(ExposesWidget && HasValue)
  constexpr Result(Widgets::Widget* widget, T&& result) : mWidget(widget) {
    this->mValue = std::forward<T>(result);
  }

  template <std::convertible_to<TValue> T>
  constexpr Result(Widgets::Widget* enableDisableTarget, T&& result)
    requires(HasWidget && !ExposesWidget && HasValue)
    : mWidget(enableDisableTarget) {
    this->mValue = std::forward<T>(result);
  }

  template <void (*TOtherEndWidget)(), class... TOtherMixins>
    requires(
      HasWidget == Result<TOtherEndWidget, TValue, TOtherMixins...>::HasWidget
      && ExposesWidget
        == Result<TOtherEndWidget, TValue, TOtherMixins...>::
          ExposesWidget)
  constexpr Result(
    const Result<TOtherEndWidget, TValue, TOtherMixins...>& other)
    : mWidget(other.mWidget) {
    if constexpr (HasValue) {
      this->mValue = other.mValue;
    }
  }

  template <
    std::convertible_to<TValue> T,
    void (*TOtherEndWidget)(),
    class... TOtherMixins>
    requires(
      HasWidget && HasValue
      && Result<TOtherEndWidget, void, TOtherMixins...>::HasWidget
      && ExposesWidget
        == Result<TOtherEndWidget, void, TOtherMixins...>::ExposesWidget)
  constexpr Result(
    const Result<TOtherEndWidget, void, TOtherMixins...>& other,
    T&& result)
    : mWidget(other.mWidget) {
    this->mValue = std::forward<T>(result);
  }

  [[nodiscard]] bool WasActivated() noexcept
    requires ExposesWidget
  {
    return widget_from_result(this)->WasActivated();
  }

  [[nodiscard]] bool WasContextActivated() noexcept
    requires ExposesWidget
  {
    return widget_from_result(this)->WasContextActivated();
  }

 private:
  FELLY_NO_UNIQUE_ADDRESS
  std::conditional_t<HasWidget, Widgets::Widget*, std::monostate> mWidget {};
};
}// namespace FredEmmott::GUI::Immediate