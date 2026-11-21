#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <span>
#include <string>

#include "i2c_device.hpp"

// ITE IT8915FN: the monitoring chip on ASUS ROG Astral cards that measures
// each of the six 12V pins of the 12V-2x6 connector.
namespace astral::it8915
{

inline constexpr std::uint8_t address = 0x2B;        // 7-bit i2c address
inline constexpr std::uint8_t power_register = 0x80; // first byte of pin data
inline constexpr std::size_t pin_count = 6;
inline constexpr std::size_t block_size = pin_count * 4; // 2B volts + 2B amps per pin

struct PinReading
{
    double volts{};
    double amps{};
    constexpr double watts() const { return volts * amps; }
};

// Index 0 is pin 1, index 5 is pin 6.
using Readings = std::array<PinReading, pin_count>;

// Pure function: raw register block -> readings. No hardware needed, so this
// is what the unit tests exercise.
Readings decode(std::span<const std::uint8_t, block_size> raw);

// True when every pin voltage looks like a 12V rail. Used to tell a real
// IT8915 apart from some other device answering at the same address.
bool plausible(const Readings& readings);

std::expected<Readings, std::string> read(const I2cDevice& device);

using ByteReader = std::function<std::expected<std::uint8_t, std::string>(std::uint8_t reg)>;

std::expected<std::uint16_t, std::string> read_stable_u16(const ByteReader& read_byte,
                                                          std::uint8_t reg);

} // namespace astral::it8915
