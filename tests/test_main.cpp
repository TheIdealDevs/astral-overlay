// Minimal test runner with no framework: each CHECK that fails is reported
// and the process exits non-zero so CTest marks the run as failed.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "discovery.hpp"
#include "it8915.hpp"

namespace
{

int failures = 0;

#define CHECK(condition)                                                                           \
    do                                                                                             \
    {                                                                                              \
        if (!(condition))                                                                          \
        {                                                                                          \
            std::cerr << __FILE__ << ':' << __LINE__ << ": " #condition "\n";                      \
            ++failures;                                                                            \
        }                                                                                          \
    }                                                                                              \
    while (false)

bool near(double a, double b) { return std::abs(a - b) < 1e-9; }

struct FakeBus
{
    std::vector<std::uint8_t> script;
    std::size_t calls = 0;

    astral::it8915::ByteReader reader()
    {
        return [this](std::uint8_t) -> std::expected<std::uint8_t, std::string> {
            if (calls >= script.size())
            {
                return std::unexpected(std::string{"script exhausted"});
            }
            return script[calls++];
        };
    }
};

void test_decode_reverses_rails_and_scales()
{
    using namespace astral::it8915;
    std::array<std::uint8_t, block_size> raw{};

    // Rail 0 (first 4 bytes) is pin 6: 12.264 V = 0x2FE8, 1.240 A = 0x04D8
    raw[0] = 0x2F;
    raw[1] = 0xE8;
    raw[2] = 0x04;
    raw[3] = 0xD8;
    // Rail 5 (last 4 bytes) is pin 1: 12.256 V = 0x2FE0, 1.160 A = 0x0488
    raw[20] = 0x2F;
    raw[21] = 0xE0;
    raw[22] = 0x04;
    raw[23] = 0x88;

    const Readings readings = decode(raw);
    CHECK(near(readings[5].volts, 12.264));
    CHECK(near(readings[5].amps, 1.240));
    CHECK(near(readings[0].volts, 12.256));
    CHECK(near(readings[0].amps, 1.160));
    CHECK(near(readings[0].watts(), 12.256 * 1.160));
}

void test_plausible()
{
    using namespace astral::it8915;
    Readings readings{};
    CHECK(!plausible(readings)); // all zeros: nothing there

    for (auto& pin : readings)
        pin.volts = 12.2;
    CHECK(plausible(readings));

    readings[3].volts = 65.535; // 0xFFFF, what a floating bus reads as
    CHECK(!plausible(readings));
}

void test_bus_discovery()
{
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "astral_test_sysfs";
    fs::remove_all(root);

    const auto add_bus = [&](const char* dir, const char* name) {
        fs::create_directories(root / dir);
        std::ofstream{root / dir / "name"} << name << '\n';
    };
    add_bus("i2c-0", "SMBus PIIX4 adapter port 0 at 0b00");
    add_bus("i2c-14", "NVIDIA i2c adapter 0 at 1:00.0");
    add_bus("i2c-15", "NVIDIA i2c adapter 1 at 1:00.0");
    add_bus("i2c-3", "NVIDIA i2c adapter 5 at 1:00.0");
    add_bus("0-0050", "not a bus");                       // device entries live here too
    add_bus("i2c-20", "NVIDIA i2c adapter 10 at 1:00.0"); // Trap

    const auto buses = astral::sensor_buses(root);
    CHECK(buses.size() == 1);
    if (buses.size() == 1)
    {
        CHECK(buses[0].number == 15);
    }

    CHECK(astral::sensor_buses(root / "does-not-exist").empty());
    const auto found = astral::sensor_bus(15, root);
    CHECK(found);
    if (found)
    {
        CHECK(found->number == 15);
    }
    CHECK(!astral::sensor_bus(14, root));
    CHECK(!astral::sensor_bus(0, root));
    CHECK(!astral::sensor_bus(99, root));
    fs::remove_all(root);
}

void test_is_sensor_bus()
{
    CHECK(astral::is_sensor_bus("NVIDIA i2c adapter 1 at 1:00.0"));
    CHECK(!astral::is_sensor_bus("NVIDIA i2c adapter 10 at 1:00.0"));
    CHECK(!astral::is_sensor_bus("SMBus PIIX4 adapter port 0 at 0b00"));
}

void test_read_stable_u16_stable_value()
{
    FakeBus bus{.script = {0x2F, 0xE8, 0x2F}};

    const auto value = astral::it8915::read_stable_u16(bus.reader(), 0x80);

    CHECK(value);
    if (value)
    {
        CHECK(*value == 0x2FE8);
    }
    CHECK(bus.calls == 3);
}

} // namespace

int main()
{
    test_decode_reverses_rails_and_scales();
    test_plausible();
    test_bus_discovery();
    test_is_sensor_bus();
    test_read_stable_u16_stable_value();

    if (failures == 0)
    {
        std::cout << "all tests passed\n";
    }
    return failures == 0 ? 0 : 1;
}
