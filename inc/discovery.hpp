#pragma once

#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace astral
{

struct Bus
{
    int number{};     // N in /dev/i2c-N
    std::string name; // e.g. "NVIDIA i2c adapter 1 at 1:00.0"
};

// Lists the i2c buses the NVIDIA driver registered, by reading sysfs.
// "adapter 1" buses come first: that is where the IT8915 has been found.
// The root is a parameter so tests can point it at a fake directory.
std::vector<Bus> sensor_buses(const std::filesystem::path& sysfs_root = "/sys/bus/i2c/devices");

std::expected<Bus, std::string>
sensor_bus(int number, const std::filesystem::path& sysfs_root = "/sys/bus/i2c/devices");

// Probes each NVIDIA bus and returns the first one with a plausible IT8915.
std::expected<Bus, std::string> find_it8915();

bool is_sensor_bus(std::string_view name);

} // namespace astral
