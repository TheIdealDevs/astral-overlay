#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <string>

namespace astral
{

// RAII handle to one device on a Linux i2c bus (/dev/i2c-N).
// Owns the file descriptor: move-only, closed in the destructor.
class I2cDevice
{
  public:
    // `address` is the plain 7-bit address. (The Windows NVAPI code uses
    // 0x2B << 1 because NVAPI wants the 8-bit form; the kernel does not.)
    static std::expected<I2cDevice, std::string> open(int bus, std::uint8_t address);

    I2cDevice(I2cDevice&& other) noexcept;
    I2cDevice& operator=(I2cDevice&& other) noexcept;
    I2cDevice(const I2cDevice&) = delete;
    I2cDevice& operator=(const I2cDevice&) = delete;
    ~I2cDevice();

    // SMBus "read byte data": one register, one byte.
    std::expected<std::uint8_t, std::string> read_byte(std::uint8_t reg) const;

    // Fills `out` from consecutive registers starting at `start_reg`,
    // one SMBus byte read per register.
    std::expected<void, std::string> read_bytes(std::uint8_t start_reg,
                                                std::span<std::uint8_t> out) const;

  private:
    explicit I2cDevice(int fd) noexcept : fd_{fd} {}
    void close() noexcept;

    int fd_{-1};
};

} // namespace astral
