#include "it8915.hpp"

#include <algorithm>

namespace astral::it8915
{

namespace
{

constexpr std::uint16_t be16(std::uint8_t high, std::uint8_t low)
{
    return static_cast<std::uint16_t>((high << 8) | low);
}

} // namespace

Readings decode(std::span<const std::uint8_t, block_size> raw)
{
    Readings readings{};

    // The chip stores 4 bytes per rail: big-endian millivolts, then big-endian
    // milliamps. Rails come out in reverse: rail 0 is pin 6, rail 5 is pin 1.
    for (std::size_t rail = 0; rail < pin_count; ++rail)
    {
        const std::size_t offset = rail * 4;
        const std::size_t pin_index = pin_count - 1 - rail;

        readings[pin_index] = PinReading{
            .volts = be16(raw[offset], raw[offset + 1]) / 1000.0,
            .amps = be16(raw[offset + 2], raw[offset + 3]) / 1000.0,
        };
    }
    return readings;
}

bool plausible(const Readings& readings)
{
    return std::ranges::all_of(
        readings, [](const PinReading& pin) { return pin.volts >= 10.0 && pin.volts <= 14.0; });
}

std::expected<Readings, std::string> read(const I2cDevice& device)
{
    std::array<std::uint8_t, block_size> raw{};
    if (const auto result = device.read_bytes(power_register, raw); !result)
    {
        return std::unexpected(result.error());
    }
    return decode(raw);
}

} // namespace astral::it8915
