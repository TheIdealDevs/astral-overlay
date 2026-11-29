#include "i2c_device.hpp"

#include <cerrno>
#include <cstring>
#include <format>
#include <utility>

#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace astral
{

std::expected<I2cDevice, std::string> I2cDevice::open(int bus, std::uint8_t address)
{
    const std::string path = std::format("/dev/i2c-{}", bus);

    const int fd = ::open(path.c_str(), O_RDWR | O_CLOEXEC);
    if (fd < 0)
    {
        return std::unexpected(std::format("open {}: {}", path, std::strerror(errno)));
    }

    // Tell the kernel which device on this bus later calls are aimed at.
    if (::ioctl(fd, I2C_SLAVE, static_cast<unsigned long>(address)) < 0)
    {
        const int saved = errno;
        ::close(fd);
        return std::unexpected(
            std::format("select 0x{:02X} on {}: {}", address, path, std::strerror(saved)));
    }

    return I2cDevice{fd};
}

I2cDevice::I2cDevice(I2cDevice&& other) noexcept : m_fd{std::exchange(other.m_fd, -1)} {}

I2cDevice& I2cDevice::operator=(I2cDevice&& other) noexcept
{
    if (this != &other)
    {
        close();
        m_fd = std::exchange(other.m_fd, -1);
    }
    return *this;
}

I2cDevice::~I2cDevice() { close(); }

void I2cDevice::close() noexcept
{
    if (m_fd >= 0)
    {
        ::close(m_fd);
        m_fd = -1;
    }
}

std::expected<std::uint8_t, std::string> I2cDevice::readByte(std::uint8_t reg) const
{
    i2c_smbus_data data{};
    i2c_smbus_ioctl_data request{};
    request.read_write = I2C_SMBUS_READ;
    request.command = reg;
    request.size = I2C_SMBUS_BYTE_DATA;
    request.data = &data;

    if (::ioctl(m_fd, I2C_SMBUS, &request) < 0)
    {
        return std::unexpected(
            std::format("read register 0x{:02X}: {}", reg, std::strerror(errno)));
    }
    return data.byte;
}

std::expected<void, std::string> I2cDevice::readBytes(std::uint8_t startReg,
                                                      std::span<std::uint8_t> out) const
{
    for (std::size_t i = 0; i < out.size(); ++i)
    {
        const auto reg = static_cast<std::uint8_t>(startReg + i);
        const auto byte = readByte(reg);
        if (!byte)
        {
            return std::unexpected(byte.error());
        }
        out[i] = *byte;
    }
    return {};
}

} // namespace astral
