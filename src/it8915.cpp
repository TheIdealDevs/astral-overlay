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

Readings decode(std::span<const std::uint8_t, blockSize> raw)
{
    Readings readings{};

    // The chip stores 4 bytes per rail: big-endian millivolts, then big-endian
    // milliamps. Rails come out in reverse: rail 0 is pin 6, rail 5 is pin 1.
    for (std::size_t rail = 0; rail < pinCount; ++rail)
    {
        const std::size_t offset = rail * 4;
        const std::size_t pinIndex = pinCount - 1 - rail;

        readings[pinIndex] = PinReading{
            .volts = be16(raw[offset], raw[offset + 1]) / 1000.0,
            .amps = be16(raw[offset + 2], raw[offset + 3]) / 1000.0,
        };
    }
    return readings;
}

bool plausible(const Readings& readings)
{
    return std::ranges::all_of(readings, [](const PinReading& pin)
                               { return pin.volts >= 10.0 && pin.volts <= 14.0; });
}

std::expected<Readings, std::string> read(const I2cDevice& device)
{
    std::array<std::uint8_t, blockSize> raw{};
    if (const auto result = device.readBytes(powerRegister, raw); !result)
    {
        return std::unexpected(result.error());
    }
    return decode(raw);
}

std::expected<std::uint16_t, std::string> readStableU16(const ByteReader& readByte,
                                                        std::uint8_t reg)
{
    constexpr int maxAttempts = 3;
    const auto lowReg = static_cast<std::uint8_t>(reg + 1);

    for (int attempt = 0; attempt < maxAttempts; ++attempt)
    {
        const auto highBefore = readByte(reg);
        if (!highBefore)
        {
            return std::unexpected(highBefore.error());
        }

        const auto low = readByte(lowReg);
        if (!low)
        {
            return std::unexpected(low.error());
        }

        const auto highAfter = readByte(reg);
        if (!highAfter)
        {
            return std::unexpected(highAfter.error());
        }

        if (*highBefore == *highAfter)
        {
            return be16(*highBefore, *low);
        }
    }

    return std::unexpected(std::string{"register value kept changing during read"});
}

} // namespace astral::it8915
