#include "notifier.hpp"

#include <cstring>
#include <format>
#include <iostream>

#include <systemd/sd-bus.h>

namespace astral::monitor
{

namespace
{

int urgencyFor(Level level)
{
    switch (level)
    {
    case Level::critical:
        return 2;
    case Level::warning:
        return 1;
    case Level::ok:
        break;
    }
    return 0;
}

const char* summaryFor(Level level)
{
    switch (level)
    {
    case Level::critical:
        return "Astral Overlay: critical pin current";
    case Level::warning:
        return "Astral Overlay: pin current warning";
    case Level::ok:
        break;
    }
    return "Astral Overlay: back to normal";
}

const char* soundNameFor(Level level)
{
    switch (level)
    {
    case Level::critical:
    case Level::warning:
        return "dialog-warning";
    case Level::ok:
        break;
    }
    return nullptr;
}

} // namespace

Notifier::Notifier()
{
    sd_bus* bus{};
    if (sd_bus_open_user(&bus) >= 0)
    {
        m_bus = bus;
    }
}

Notifier::~Notifier()
{
    if (m_bus)
    {
        sd_bus_unref(m_bus);
    }
}

AlertHandler Notifier::handler() const
{
    return [this](const Alert& alert) { send(alert); };
}

bool Notifier::send(const Alert& alert) const
{
    if (!m_bus)
    {
        return false;
    }

    sd_bus_message* msg{};
    int r = sd_bus_message_new_method_call(m_bus, &msg, "org.freedesktop.Notifications",
                                           "/org/freedesktop/Notifications",
                                           "org.freedesktop.Notifications", "Notify");
    if (r >= 0)
    {
        r = sd_bus_message_append(msg, "susss", "Astral Overlay", UINT32_C(0), "",
                                  summaryFor(alert.level), alert.message.c_str());
    }
    if (r >= 0)
    {
        char* emptyActions[] = {nullptr};
        r = sd_bus_message_append_strv(msg, emptyActions);
    }
    if (r >= 0)
    {
        r = sd_bus_message_open_container(msg, 'a', "{sv}");
    }
    if (r >= 0)
    {
        r = sd_bus_message_open_container(msg, 'e', "sv");
    }
    if (r >= 0)
    {
        r = sd_bus_message_append(msg, "s", "urgency");
    }
    if (r >= 0)
    {
        r = sd_bus_message_open_container(msg, 'v', "i");
    }
    if (r >= 0)
    {
        r = sd_bus_message_append(msg, "i", urgencyFor(alert.level));
    }
    if (r >= 0)
    {
        r = sd_bus_message_close_container(msg);
    }
    if (r >= 0)
    {
        r = sd_bus_message_close_container(msg);
    }
    if (r >= 0)
    {
        r = sd_bus_message_open_container(msg, 'e', "sv");
    }
    if (r >= 0)
    {
        r = sd_bus_message_append(msg, "s", "desktop-entry");
    }
    if (r >= 0)
    {
        r = sd_bus_message_open_container(msg, 'v', "s");
    }
    if (r >= 0)
    {
        r = sd_bus_message_append(msg, "s", "astral-overlay");
    }
    if (r >= 0)
    {
        r = sd_bus_message_close_container(msg);
    }
    if (r >= 0)
    {
        r = sd_bus_message_close_container(msg);
    }

    const char* soundName = soundNameFor(alert.level);
    if (soundName && r >= 0)
    {
        r = sd_bus_message_open_container(msg, 'e', "sv");
    }
    if (soundName && r >= 0)
    {
        r = sd_bus_message_append(msg, "s", "sound-name");
    }
    if (soundName && r >= 0)
    {
        r = sd_bus_message_open_container(msg, 'v', "s");
    }
    if (soundName && r >= 0)
    {
        r = sd_bus_message_append(msg, "s", soundName);
    }
    if (soundName && r >= 0)
    {
        r = sd_bus_message_close_container(msg);
    }
    if (soundName && r >= 0)
    {
        r = sd_bus_message_close_container(msg);
    }

    if (r >= 0)
    {
        r = sd_bus_message_close_container(msg);
    }
    if (r >= 0)
    {
        r = sd_bus_message_append(msg, "i", INT32_C(0));
    }

    sd_bus_error error{};
    if (r >= 0)
    {
        r = sd_bus_call(m_bus, msg, 0, &error, nullptr);
    }

    if (r < 0)
    {
        std::cerr << std::format("notification failed: {}\n",
                                 error.message ? error.message : std::strerror(-r));
    }

    sd_bus_error_free(&error);
    sd_bus_message_unref(msg);

    return r >= 0;
}

} // namespace astral::monitor
