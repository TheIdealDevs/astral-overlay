#pragma once

struct sd_bus;

#include "monitor.hpp"

namespace astral::monitor
{

// Sends desktop notifications over the session D-Bus
// (org.freedesktop.Notifications). Owns the bus connection.
class Notifier
{
public:
    Notifier();
    ~Notifier();

    Notifier(const Notifier&) = delete;
    Notifier& operator=(const Notifier&) = delete;

    AlertHandler handler() const;

    bool send(const Alert& alert) const;

private:
    sd_bus* m_bus{};
};

} // namespace astral::monitor
