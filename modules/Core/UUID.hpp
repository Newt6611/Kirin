#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace kirin {

class UUID {
  public:
    UUID() = default;
    explicit UUID(std::array<std::uint8_t, 16> bytes);
    static UUID Generate();
    static UUID FromString(std::string_view value);
    std::string ToString() const;
    constexpr bool operator==(const UUID&) const = default;

  private:
    std::array<std::uint8_t, 16> bytes_{};
};

} // namespace kirin
