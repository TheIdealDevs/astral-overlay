#include "discovery.hpp"

#include <algorithm>
#include <charconv>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <string_view>

#include "i2c_device.hpp"
#include "it8915.hpp"

namespace astral
{

namespace
{

constexpr std::string_view dirPrefix = "i2c-";
constexpr std::string_view preferredPrefix = "NVIDIA i2c adapter 1 ";

} // namespace

std::vector<Bus> sensorBuses(const std::filesystem::path& sysfsRoot)
{
    std::vector<Bus> buses;

    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator{sysfsRoot, ec})
    {
        // Directory names look like "i2c-15"; pull the number out.
        const std::string dir = entry.path().filename().string();
        if (!dir.starts_with(dirPrefix))
        {
            continue;
        }
        int number{};
        const char* first = dir.data() + dirPrefix.size();
        const char* last = dir.data() + dir.size();
        if (const auto [end, err] = std::from_chars(first, last, number);
            err != std::errc{} || end != last)
        {
            continue;
        }

        std::ifstream nameFile{entry.path() / "name"};
        std::string name;
        if (!std::getline(nameFile, name) || !isSensorBus(name))
        {
            continue;
        }
        buses.push_back(Bus{.number = number, .name = std::move(name)});
    }

    // Preferred adapters first, then by bus number.
    std::ranges::sort(buses, [](const Bus& a, const Bus& b) { return a.number < b.number; });
    return buses;
}

std::expected<Bus, std::string> findIt8915()
{
    const auto buses = sensorBuses();
    if (buses.empty())
    {
        return std::unexpected(
            std::string{"no NVIDIA i2c buses found (is the nvidia driver loaded, and i2c-dev? "
                        "try: sudo modprobe i2c-dev)"});
    }

    std::string lastError;
    for (const Bus& bus : buses)
    {
        const auto device = I2cDevice::open(bus.number, it8915::address);
        if (!device)
        {
            lastError = device.error();
            continue;
        }
        const auto readings = it8915::read(*device);
        if (!readings)
        {
            lastError = readings.error();
            continue;
        }
        if (it8915::plausible(*readings))
        {
            return bus;
        }
    }

    return std::unexpected(
        std::format("no IT8915 answered on {} NVIDIA i2c bus(es){}", buses.size(),
                    lastError.empty() ? "" : " (last error: " + lastError + ")"));
}

bool isSensorBus(std::string_view name) { return name.starts_with(preferredPrefix); }

std::expected<Bus, std::string> sensorBus(int number, const std::filesystem::path& sysfsRoot)
{
    const std::filesystem::path path = sysfsRoot / std::format("i2c-{}", number) / "name";
    std::ifstream nameFile{path};
    std::string name;
    if (!std::getline(nameFile, name))
    {
        return std::unexpected(std::format("bus i2c-{} does not exist", number));
    }
    if (!isSensorBus(name))
    {
        return std::unexpected(std::format("Bus {} is not a valid sensor", name));
    }

    return Bus{.number = number, .name = std::move(name)};
}

} // namespace astral
