#include <array>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <string>
#include <sys/ioctl.h>
#include <system_error>
#include <thread>
#include <unistd.h>
#include <vector>

#include "I2cDevice.h"

// The RK3568 6.1 BSP kernel accepts the legacy I2C_TIMEOUT ioctl number
// 0x0702 (value in 10 ms units) and rejects the modern _IOW('r', 0x67, ...)
// encoding with ENOTTY. Keep the legacy number: the toolchain header may
// define the _IOW form, and that form breaks the timeout setup.
constexpr int kI2cTimeoutLegacy = 0x0702;

I2cDevice::I2cDevice (const std::string &device, const int addr) :
        _addr(addr),
        _fd(open(device.c_str(), O_RDWR | O_CLOEXEC))
{
    if (_fd < 0)
    {
        const int err = errno;
        throw std::system_error(err, std::system_category(), "Failed to open I2C device: " + device);
    }

    if (ioctl(_fd, I2C_SLAVE, addr) < 0)
    {
        // close() may overwrite errno; capture the ioctl failure first.
        const int err = errno;
        close(_fd);
        _fd = -1;

        throw std::system_error(err, std::system_category(), "Failed to set I2C target address");
    }

    // Hard requirement: without it a hung bus blocks a transaction indefinitely.
    if (ioctl(_fd, kI2cTimeoutLegacy, TimeoutMs) < 0)
    {
        // close() may overwrite errno; capture the ioctl failure first.
        const int err = errno;
        close(_fd);
        _fd = -1;

        throw std::system_error(err, std::system_category(), "Failed to set I2C bus timeout");
    }
}

I2cDevice::I2cDevice (I2cDevice &&other) noexcept : _addr(other._addr), _fd(other._fd), _lastError(other._lastError)
{
    other._fd        = -1;
    other._lastError = 0;
}

I2cDevice &I2cDevice::operator= (I2cDevice &&other) noexcept
{
    if (this != &other)
    {
        if (_fd >= 0)
            close(_fd);

        _fd        = other._fd;
        _addr      = other._addr;
        _lastError = other._lastError;

        other._fd        = -1;
        other._lastError = 0;
    }
    return *this;
}

I2cDevice::~I2cDevice ()
{
    if (_fd >= 0)
        close(_fd);
}

std::vector<uint8_t> I2cDevice::ReadRegs (uint8_t reg, const size_t len) const
{
    for (int attempt = 1;; ++attempt)
    {
        i2c_rdwr_ioctl_data    packets {};
        std::array<i2c_msg, 2> messages {};

        messages[0].addr  = _addr;
        messages[0].flags = 0;
        messages[0].len   = 1;
        messages[0].buf   = &reg;

        std::vector<uint8_t> buf(len);
        messages[1].addr  = _addr;
        messages[1].flags = I2C_M_RD;
        messages[1].len   = len;
        messages[1].buf   = buf.data();

        packets.msgs  = messages.data();
        packets.nmsgs = 2;

        if (ioctl(_fd, I2C_RDWR, &packets) >= 0)
        {
            _lastError = 0;
            return buf;
        }

        if (attempt >= Attempts)
        {
            const int err = errno;
            _lastError    = err;
            throw std::system_error(err, std::system_category(), "Failed to read register after " + std::to_string(Attempts) + " attempts");
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(RetryMs));
    }
}

uint8_t I2cDevice::ReadReg (const uint8_t reg) const
{
    return ReadRegs(reg, 1)[0];
}

void I2cDevice::WriteRegs (const uint8_t reg, const std::vector<uint8_t> &values) const
{
    std::vector<uint8_t> buf;

    buf.reserve(values.size() + 1);
    buf.push_back(reg);
    buf.insert(buf.end(), values.begin(), values.end());

    for (int attempt = 1;; ++attempt)
    {
        i2c_rdwr_ioctl_data packets {};
        i2c_msg             message {};

        message.addr  = _addr;
        message.flags = 0;
        message.len   = buf.size();
        message.buf   = buf.data();

        packets.msgs  = &message;
        packets.nmsgs = 1;

        if (ioctl(_fd, I2C_RDWR, &packets) >= 0)
        {
            _lastError = 0;
            return;
        }

        if (attempt >= Attempts)
        {
            const int err = errno;
            _lastError    = err;
            throw std::system_error(err, std::system_category(), "Failed to write register after " + std::to_string(Attempts) + " attempts");
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(RetryMs));
    }
}

void I2cDevice::WriteReg (const uint8_t reg, uint8_t value) const
{
    WriteRegs(reg, { value });
}
