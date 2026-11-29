#include "monitor.hpp"

#include <algorithm>
#include <chrono>
#include <format>

namespace astral::monitor
{

namespace
{

struct Summary
{
    double maxAmps{};
    double minAmps{};
    std::size_t worst{};

    double spread() const { return maxAmps - minAmps; }
};

Summary summarize(const it8915::Readings& readings)
{
    const auto amps = [](const it8915::PinReading& pin) { return pin.amps; };
    const auto maxIt = std::ranges::max_element(readings, {}, amps);
    const auto minIt = std::ranges::min_element(readings, {}, amps);

    return Summary{
        .maxAmps = maxIt->amps,
        .minAmps = minIt->amps,
        .worst = static_cast<std::size_t>(std::ranges::distance(readings.begin(), maxIt)),
    };
}

Level classify(const Summary& summary, const Config& config)
{
    if (summary.maxAmps >= config.critAmps)
    {
        return Level::critical;
    }
    if (summary.maxAmps >= config.warnAmps || summary.spread() > config.imbalanceAmps)
    {
        return Level::warning;
    }
    return Level::ok;
}

std::string describe(const Summary& summary, Level level, const Config& config)
{
    if (level == Level::critical)
    {
        return std::format("Pin {} at {:.2f} A, limit is {:.1f} A", summary.worst + 1,
                           summary.maxAmps, config.critAmps);
    }
    if (summary.maxAmps >= config.warnAmps)
    {
        return std::format("Pin {} at {:.2f} A, warning at {:.1f} A", summary.worst + 1,
                           summary.maxAmps, config.warnAmps);
    }
    return std::format("Pin current spread {:.2f} A, limit is {:.1f} A", summary.spread(),
                       config.imbalanceAmps);
}

} // namespace

Monitor::Monitor(Config config, AlertHandler handler)
    : m_config{config}, m_handler{std::move(handler)}
{
}

void Monitor::observe(const it8915::Readings& readings)
{
    const Summary summary = summarize(readings);
    const Level level = classify(summary, m_config);

    if (level == m_pendingLevel)
    {
        ++m_pendingCount;
    }
    else
    {
        m_pendingLevel = level;
        m_pendingCount = 1;
    }

    const int needed = std::max(1, m_config.consecutiveSamples);
    if (m_pendingCount < needed || level == m_currentLevel)
    {
        return;
    }

    const Level previous = m_currentLevel;
    m_currentLevel = level;
    const auto now = std::chrono::steady_clock::now();

    if (level == Level::ok)
    {
        m_lastAlert = now;
        m_handler(Alert{.level = Level::ok, .message = "Pins back within range"});
        return;
    }

    const bool escalate = level == Level::critical && previous != Level::critical;
    if (!escalate && now - m_lastAlert < m_config.cooldown)
    {
        return;
    }

    m_lastAlert = now;
    m_handler(Alert{.level = level, .message = describe(summary, level, m_config)});
}

} // namespace astral::monitor
