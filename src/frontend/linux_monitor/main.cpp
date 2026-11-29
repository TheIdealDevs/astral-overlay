#include <array>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <format>
#include <iostream>
#include <string_view>
#include <thread>

#include <systemd/sd-daemon.h>

#include "discovery.hpp"
#include "i2c_device.hpp"
#include "it8915.hpp"
#include "monitor.hpp"
#include "notifier.hpp"

namespace
{

volatile std::sig_atomic_t stopRequested = 0;
void onSignal(int) { stopRequested = 1; }

int notifyTest()
{
    const astral::monitor::Notifier notifier;

    const std::array tests = {
        astral::monitor::Alert{.level = astral::monitor::Level::warning,
                               .message = "TEST: Pin current spread 3.50 A, limit is 3.0 A"},
        astral::monitor::Alert{.level = astral::monitor::Level::critical,
                               .message = "TEST: Pin 6 at 9.50 A, limit is 9.2 A"},
        astral::monitor::Alert{.level = astral::monitor::Level::ok,
                               .message = "TEST: Pins back within range"},
    };

    for (const auto& alert : tests)
    {
        if (!notifier.send(alert))
        {
            std::cerr << "error: could not send notification (is the session bus running?)\n";
            return EXIT_FAILURE;
        }
    }

    std::cout << "sent three test notifications\n";
    return EXIT_SUCCESS;
}

} // namespace

int main(int argc, char** argv)
{
    if (argc > 1 && std::string_view{argv[1]} == "--notify-test")
    {
        return notifyTest();
    }
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    const auto bus = astral::findIt8915();
    if (!bus)
    {
        std::cerr << std::format("error: {}\n", bus.error());
        return EXIT_FAILURE;
    }

    const auto device = astral::I2cDevice::open(bus->number, astral::it8915::address);
    if (!device)
    {
        std::cerr << std::format("error: {}\n", device.error());
        return EXIT_FAILURE;
    }

    astral::monitor::Notifier notifier;
    astral::monitor::Monitor monitor{astral::monitor::Config{}, notifier.handler()};

    sd_notify(0, "READY=1");

    while (!stopRequested)
    {
        const auto readings = astral::it8915::read(*device);
        if (readings)
        {
            monitor.observe(*readings);
        }
        else
        {
            std::cerr << std::format("error: {}\n", readings.error());
        }
        std::this_thread::sleep_for(std::chrono::seconds{1});
    }

    return EXIT_SUCCESS;
}
