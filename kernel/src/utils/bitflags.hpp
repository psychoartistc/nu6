#pragma once

#include <bitset>
#include <concepts>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace utils {
template <typename E>
concept scoped_enum =
    std::is_enum_v<E> && !std::is_convertible_v<E, std::underlying_type_t<E>>;

template <scoped_enum E, std::size_t N = static_cast<std::size_t>(E::count)>
class bitflags {
private:
  std::bitset<N> m_bits;

  static constexpr std::size_t to_index(E flag) noexcept {
    return static_cast<std::underlying_type_t<E>>(flag);
  }

public:
  constexpr bitflags() noexcept = default;

  template <std::same_as<E>... Flags>
  constexpr bitflags(Flags... flags) noexcept {
    (set(flags), ...);
  }

  constexpr bitflags &set(E flag, bool value = true) noexcept {
    m_bits.set(to_index(flag), value);
    return *this;
  }

  constexpr bitflags &reset(E flag) noexcept {
    m_bits.reset(to_index(flag));
    return *this;
  }

  constexpr bitflags &flip(E flag) noexcept {
    m_bits.flip(to_index(flag));
    return *this;
  }

  [[nodiscard]] constexpr bool test(E flag) const noexcept {
    return m_bits.test(to_index(flag));
  }

  [[nodiscard]] constexpr bool any() const noexcept { return m_bits.any(); }
  [[nodiscard]] constexpr bool none() const noexcept { return m_bits.none(); }
  [[nodiscard]] constexpr std::size_t count() const noexcept {
    return m_bits.count();
  }

  constexpr bitflags operator|(const bitflags &other) const noexcept {
    bitflags result = *this;
    result.m_bits |= other.m_bits;
    return result;
  }

  constexpr bitflags &operator|=(const bitflags &other) noexcept {
    m_bits |= other.m_bits;
    return *this;
  }

  constexpr bitflags operator&(const bitflags &other) const noexcept {
    bitflags result = *this;
    result.m_bits &= other.m_bits;
    return result;
  }

  constexpr bitflags &operator&=(const bitflags &other) noexcept {
    m_bits &= other.m_bits;
    return *this;
  }

  constexpr bool operator==(const bitflags &) const noexcept = default;
};

}; // namespace utils
