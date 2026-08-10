#include "Core/UUID.hpp"

#include <iomanip>
#include <random>
#include <sstream>
#include <stdexcept>

namespace {

std::uint8_t HexValue(char character) {
    if (character >= '0' && character <= '9') {
        return static_cast<std::uint8_t>(character - '0');
    }
    if (character >= 'a' && character <= 'f') {
        return static_cast<std::uint8_t>(character - 'a' + 10);
    }
    if (character >= 'A' && character <= 'F') {
        return static_cast<std::uint8_t>(character - 'A' + 10);
    }
    throw std::invalid_argument("UUID contains a non-hexadecimal character");
}

} // namespace

namespace kirin {

UUID::UUID(std::array<std::uint8_t, 16> bytes) : bytes_(bytes) {
}

UUID UUID::Generate() {
    std::random_device randomDevice;
    std::uniform_int_distribution<unsigned int> distribution(0U, 255U);
    std::array<std::uint8_t, 16> bytes{};
    for (std::uint8_t& byte : bytes) {
        byte = static_cast<std::uint8_t>(distribution(randomDevice));
    }
    bytes[6] = static_cast<std::uint8_t>((bytes[6] & 0x0FU) | 0x40U);
    bytes[8] = static_cast<std::uint8_t>((bytes[8] & 0x3FU) | 0x80U);
    return UUID(bytes);
}

UUID UUID::FromString(std::string_view value) {
    if (value.size() != 36U || value[8] != '-' || value[13] != '-' ||
        value[18] != '-' || value[23] != '-') {
        throw std::invalid_argument("UUID must use the 8-4-4-4-12 format");
    }

    std::array<std::uint8_t, 16> bytes{};
    std::size_t byteIndex = 0;
    for (std::size_t index = 0; index < value.size();) {
        if (value[index] == '-') {
            ++index;
            continue;
        }

        const std::uint8_t high = HexValue(value[index]);
        const std::uint8_t low = HexValue(value[index + 1]);
        bytes[byteIndex] = static_cast<std::uint8_t>((high << 4U) | low);
        ++byteIndex;
        index += 2;
    }
    return UUID(bytes);
}

std::string UUID::ToString() const {
    std::ostringstream output;
    output << std::hex << std::setfill('0');
    for (std::size_t index = 0; index < bytes_.size(); ++index) {
        output << std::setw(2) << static_cast<unsigned int>(bytes_[index]);
        if (index == 3 || index == 5 || index == 7 || index == 9) {
            output << '-';
        }
    }
    return output.str();
}

} // namespace kirin
