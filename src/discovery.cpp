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

constexpr std::string_view dir_prefix = "i2c-";
constexpr std::string_view preferred_prefix = "NVIDIA i2c adapter 1 ";

} // namespace

std::vector<Bus> sensor_buses(const std::filesystem::path& sysfs_root)
{
    std::vector<Bus> buses;

    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator{sysfs_root, ec})
    {
        // Directory names look like "i2c-15"; pull the number out.
        const std::string dir = entry.path().filename().string();
        if (!dir.starts_with(dir_prefix))
        {
            continue;
        }
        int number{};
        const char* first = dir.data() + dir_prefix.size();
        const char* last = dir.data() + dir.size();
        if (const auto [end, err] = std::from_chars(first, last, number);
            err != std::errc{} || end != last)
        {
            continue;
        }

        std::ifstream name_file{entry.path() / "name"};
        std::string name;
        if (!std::getline(name_file, name) || !is_sensor_bus(name))
        {
            continue;
        }
        buses.push_back(Bus{.number = number, .name = std::move(name)});
    }

    // Preferred adapters first, then by bus number.
    std::ranges::sort(buses, [](const Bus& a, const Bus& b) { return a.number < b.number; });
    return buses;
}

std::expected<Bus, std::string> find_it8915()
{
    const auto buses = sensor_buses();
    if (buses.empty())
    {
        return std::unexpected(
            std::string{"no NVIDIA i2c buses found (is the nvidia driver loaded, and i2c-dev? "
                        "try: sudo modprobe i2c-dev)"});
    }

    std::string last_error;
    for (const Bus& bus : buses)
    {
        const auto device = I2cDevice::open(bus.number, it8915::address);
        if (!device)
        {
            last_error = device.error();
            continue;
        }
        const auto readings = it8915::read(*device);
        if (!readings)
        {
            last_error = readings.error();
            continue;
        }
        if (it8915::plausible(*readings))
        {
            return bus;
        }
    }

    return std::unexpected(
        std::format("no IT8915 answered on {} NVIDIA i2c bus(es){}", buses.size(),
                    last_error.empty() ? "" : " (last error: " + last_error + ")"));
}

bool is_sensor_bus(std::string_view name) { return name.starts_with(preferred_prefix); }

std::expected<Bus, std::string> sensor_bus(int number, const std::filesystem::path& sysfs_root)
{
    const std::filesystem::path path = sysfs_root / std::format("i2c-{}", number) / "name";
    std::ifstream name_file{path};
    std::string name;
    if (!std::getline(name_file, name))
    {
        return std::unexpected(std::format("bus i2c-{} does not exist", number));
    }
    if (!is_sensor_bus(name))
    {
        return std::unexpected(std::format("Bus {} is not a valid sensor", name));
    }

    return Bus{.number = number, .name = std::move(name)};
}

} // namespace astral
