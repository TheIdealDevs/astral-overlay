#include <algorithm>
#include <charconv>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <format>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

#include "discovery.hpp"
#include "i2c_device.hpp"
#include "it8915.hpp"

namespace
{

// Per-pin current thresholds in amps. 9.2 A is the limit ASUS's own tool
// alarms at; the connector's pins are rated for 9.5 A.
constexpr double warnAmps = 8.0;
constexpr double critAmps = 9.2;

constexpr std::string_view red = "\x1b[91m";
constexpr std::string_view yellow = "\x1b[93m";
constexpr std::string_view green = "\x1b[92m";
constexpr std::string_view reset = "\x1b[0m";
constexpr std::string_view clearLine = "\x1b[K";

struct Options
{
    std::optional<int> bus; // unset = auto-detect
    std::chrono::milliseconds interval{1000};
    bool once{false};
};

volatile std::sig_atomic_t stopRequested = 0;
void onSignal(int) { stopRequested = 1; }

void printUsage(std::string_view program)
{
    std::cout << std::format(
        "Usage: {} [options]\n"
        "  -b, --bus N        use /dev/i2c-N instead of auto-detecting\n"
        "  -i, --interval MS  refresh interval in milliseconds (default 1000)\n"
        "  -1, --once         print one reading and exit\n"
        "  -h, --help         show this help\n",
        program);
}

std::optional<int> parseInt(std::string_view text)
{
    int value{};
    const auto [end, err] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (err != std::errc{} || end != text.data() + text.size())
    {
        return std::nullopt;
    }
    return value;
}

// Returns nullopt (after printing why) when the arguments are unusable.
std::optional<Options> parseArgs(int argc, char** argv)
{
    Options options;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view arg = argv[i];
        const bool has_value = i + 1 < argc;

        if (arg == "-h" || arg == "--help")
        {
            printUsage(argv[0]);
            std::exit(EXIT_SUCCESS);
        }
        else if (arg == "-1" || arg == "--once")
        {
            options.once = true;
        }
        else if ((arg == "-b" || arg == "--bus") && has_value)
        {
            const auto bus = parseInt(argv[++i]);
            if (!bus || *bus < 0)
            {
                std::cerr << "invalid bus number\n";
                return std::nullopt;
            }
            options.bus = *bus;
        }
        else if ((arg == "-i" || arg == "--interval") && has_value)
        {
            const auto ms = parseInt(argv[++i]);
            if (!ms || *ms < 50)
            {
                std::cerr << "interval must be at least 50 ms\n";
                return std::nullopt;
            }
            options.interval = std::chrono::milliseconds{*ms};
        }
        else
        {
            std::cerr << std::format("unknown or incomplete option: {}\n", arg);
            printUsage(argv[0]);
            return std::nullopt;
        }
    }
    return options;
}

std::string_view colorFor(double amps)
{
    if (amps >= critAmps)
        return red;
    if (amps >= warnAmps)
        return yellow;
    return green;
}

// Number of lines render() prints; used to move the cursor back up.
constexpr int renderedLines = static_cast<int>(astral::it8915::pinCount) + 3;

void render(const astral::it8915::Readings& readings)
{
    double totalWatts = 0.0;
    double totalAmps = 0.0;
    double minAmps = readings.front().amps;
    double maxAmps = readings.front().amps;

    for (std::size_t i = 0; i < readings.size(); ++i)
    {
        const auto& pin = readings[i];
        totalWatts += pin.watts();
        totalAmps += pin.amps;
        minAmps = std::min(minAmps, pin.amps);
        maxAmps = std::max(maxAmps, pin.amps);

        std::cout << std::format("  Pin {}: {:7.3f} V  {}{:6.2f} A{}  {:7.2f} W{}\n", i + 1,
                                 pin.volts, colorFor(pin.amps), pin.amps, reset, pin.watts(),
                                 clearLine);
    }

    std::cout << clearLine << '\n'
              << std::format("  Total:  {:6.2f} A  {:7.2f} W{}\n", totalAmps, totalWatts, clearLine)
              << std::format("  Spread: {:6.2f} A between highest and lowest pin{}\n",
                             maxAmps - minAmps, clearLine);
    std::cout.flush();
}

} // namespace

int main(int argc, char** argv)
{
    const auto options = parseArgs(argc, argv);
    if (!options)
    {
        return EXIT_FAILURE;
    }

    int busNumber{};
    if (options->bus)
    {
        // Check
        const auto bus = astral::sensorBus(*options->bus);
        if (!bus)
        {
            std::cerr << "error: " << bus.error() << '\n';
            return EXIT_FAILURE;
        }
        busNumber = bus->number;
    }
    else
    {
        const auto bus = astral::findIt8915();
        if (!bus)
        {
            std::cerr << "error: " << bus.error() << '\n';
            return EXIT_FAILURE;
        }
        busNumber = bus->number;
        std::cout << std::format("Found IT8915 on i2c-{} ({})\n\n", bus->number, bus->name);
    }

    const auto device = astral::I2cDevice::open(busNumber, astral::it8915::address);
    if (!device)
    {
        std::cerr << "error: " << device.error() << '\n';
        return EXIT_FAILURE;
    }

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    bool first = true;
    while (!stopRequested)
    {
        const auto readings = astral::it8915::read(*device);
        if (!readings)
        {
            std::cerr << "error: " << readings.error() << '\n';
            return EXIT_FAILURE;
        }

        if (!first)
        {
            std::cout << std::format("\x1b[{}A", renderedLines); // cursor up, redraw in place
        }
        first = false;
        render(*readings);

        if (options->once)
        {
            break;
        }
        std::this_thread::sleep_for(options->interval);
    }
    return EXIT_SUCCESS;
}
