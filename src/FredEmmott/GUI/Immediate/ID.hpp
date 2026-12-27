// Copyright 2025 Fred Emmott <fred@fredemmott.com>
// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <bit>
#include <format>
#include <source_location>
#include <string>

namespace FredEmmott::GUI_detail::immediate_detail {}

namespace FredEmmott::GUI::Immediate {
using namespace ::FredEmmott::GUI_detail;

template <class T>
concept hashable = requires(T v) {
  { std::hash<T> {}(v) } -> std::convertible_to<std::size_t>;
};

class ID;

template <class T>
struct id_traits {
  static auto to_id(const T&) noexcept = delete;
};

template <class T>
concept has_make_id = requires(const T& v) {
  { id_traits<std::decay_t<T>>::to_id(v) } -> std::convertible_to<ID>;
};

class ID final {
 public:
  using value_type = uint64_t;
  ID() = delete;

  explicit constexpr ID(const has_make_id auto& id)
    : ID(id_traits<std::decay_t<decltype(id)>>::to_id(id)) {}

  explicit constexpr ID(const std::source_location& location);

  explicit constexpr ID(const std::string_view string) : mID(Hash(string)) {}

  template <size_t N>
  explicit constexpr ID(const char (&id)[N])
    : ID(std::string_view {id, N - 1}) {}

  explicit constexpr ID(const std::integral auto id)
    : mID(static_cast<value_type>(id)) {}
  template <class T>
    requires std::is_enum_v<T> && (!has_make_id<T>)
  explicit constexpr ID(const T value) : mID(static_cast<value_type>(value)) {}

  template <hashable T>
    requires(!std::integral<T>) && (!has_make_id<T>) && (!std::is_enum_v<T>)
  explicit constexpr ID(const T& id) : mID(std::hash<T> {}(id)) {}

  template <class... TArgs>
    requires(sizeof...(TArgs) > 0)
  explicit
#ifdef __cpp_lib_constexpr_format// P3391
    constexpr
#endif
    ID(std::format_string<TArgs...> fmt, TArgs&&... args) {
    mID = Hash(std::format(fmt, std::forward<TArgs>(args)...));
  }

  [[nodiscard]]
  constexpr value_type GetValue() const noexcept {
    return mID;
  }

  [[nodiscard]]
  constexpr ID Mixin(
    const ID other = ID {std::source_location::current()}) const {
    return ID {HashMixin(mID, other.mID)};
  }

 private:
  value_type mID {};
  static_assert(sizeof(value_type) == 8);
  static constexpr value_type FNVPrime = 0x00000100000001b3;
  static constexpr value_type FNVOffsetBasis = 0xcbf29ce484222325;

  static constexpr value_type HashStep(
    const value_type hash,
    const uint8_t byte) {
    return (hash ^ byte) * FNVPrime;
  }

  template <std::integral T>
    requires(!std::same_as<uint8_t, T>)
  constexpr value_type static HashMixin(value_type hash, const T value) {
    for (auto&& byte: std::bit_cast<std::array<uint8_t, sizeof(T)>>(value)) {
      hash = HashStep(hash, byte);
    }
    return hash;
  }

  /// FNV-1a
  static constexpr value_type Hash(const std::string_view str) {
    value_type hash = FNVOffsetBasis;
    for (const auto byte: str) {
      hash = HashStep(hash, static_cast<uint8_t>(byte));
    }
    return hash;
  }
};

constexpr ID::ID(const std::source_location& location) {
  mID = Hash(location.file_name());
  mID = HashMixin(mID, location.line());
  mID = HashMixin(mID, location.column());
}

};// namespace FredEmmott::GUI::Immediate