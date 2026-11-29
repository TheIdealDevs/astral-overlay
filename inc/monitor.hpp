#pragma once

#include <chrono>
#include <functional>
#include <string>

#include "it8915.hpp"

namespace astral::monitor
{

struct Config
{
    double warnAmps{8.0};
    double critAmps{9.2};
    double imbalanceAmps{3.0};
    int consecutiveSamples{3};
    std::chrono::seconds cooldown{60};
};

enum class Level
{
    ok,
    warning,
    critical,
};

struct Alert
{
    Level level{Level::ok};
    std::string message;
};

using AlertHandler = std::function<void(const Alert&)>;

// Pure state machine: readings in, alerts out through the handler callback.
// No I/O, no platform code — the daemon supplies the device and the sender.
class Monitor
{
public:
    explicit Monitor(Config config, AlertHandler handler);

    void observe(const it8915::Readings& readings);

private:
    Config m_config;
    AlertHandler m_handler;
    Level m_currentLevel{Level::ok};
    Level m_pendingLevel{Level::ok};
    int m_pendingCount{};
    std::chrono::steady_clock::time_point m_lastAlert{};
};

} // namespace astral::monitor
