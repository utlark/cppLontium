#pragma once

#include <cstdint>
#include <string>
#include <vector>

/**
 * @brief Minimal Linux i2c-dev register access for a single target device.
 *
 * Opens an i2c-dev node (for example @c /dev/i2c-2), binds the 7-bit target
 * address with the I2C_SLAVE ioctl, and sets the bus timeout. Each read and
 * write is retried with a short pause before it is reported as a failure.
 */
class I2cDevice
{
public:
    /**
     * @brief Opens the I2C device and sets the target address.
     *
     * Uses the default bus timeout (100 ms) and retry count (3).
     *
     * @param device I2C device path, for example @c "/dev/i2c-2".
     * @param addr   7-bit I2C target address.
     * @throws std::system_error if the device cannot be opened, the target
     *         address cannot be set, or the bus timeout cannot be set.
     */
    I2cDevice (const std::string &device, int addr);

    I2cDevice (const I2cDevice &)            = delete;
    I2cDevice &operator= (const I2cDevice &) = delete;

    /**
     * @brief Move constructor: transfers the file descriptor.
     * @param other Source; its descriptor is invalidated.
     */
    I2cDevice (I2cDevice &&other) noexcept;

    /**
     * @brief Move assignment: transfers the file descriptor, closing the
     *        current one first.
     * @param other Source; its descriptor is invalidated.
     * @return Reference to this object.
     */
    I2cDevice &operator= (I2cDevice &&other) noexcept;

    /**
     * @brief Closes the device file.
     */
    ~I2cDevice ();

    /**
     * @brief Reads a burst of consecutive registers.
     *
     * @param reg First register address (auto-incremented for the burst).
     * @param len Number of bytes to read.
     * @return The register values, starting with @c reg.
     * @throws std::system_error if all attempts fail.
     */
    [[nodiscard]] std::vector<uint8_t> ReadRegs (uint8_t reg, size_t len) const;

    /**
     * @brief Reads a single register.
     *
     * @param reg Register address.
     * @return The register value.
     * @throws std::system_error if all attempts fail.
     */
    [[nodiscard]] uint8_t ReadReg (uint8_t reg) const;

    /**
     * @brief Writes a burst of consecutive registers.
     *
     * @param reg   First register address (auto-incremented for the burst).
     * @param values The register values to write.
     * @throws std::system_error if all attempts fail.
     */
    void WriteRegs (uint8_t reg, const std::vector<uint8_t> &values) const;

    /**
     * @brief Writes a single register.
     *
     * @param reg   Register address.
     * @param value The value to write.
     * @throws std::system_error if all attempts fail.
     */
    void WriteReg (uint8_t reg, uint8_t value) const;

    /**
     * @brief errno of the last failed I2C operation on this bus.
     *
     * 0 if no operation has failed since the open. A caller that catches
     * std::system_error or sees an all-NACK snapshot can report the bus
     * error: EACCES is a NACK, ETIMEDOUT is a hung bus.
     */
    [[nodiscard]] int LastError () const
    {
        return _lastError;
    }

private:
    int         _addr      = -1;          ///< 7-bit I2C target address.
    int         _fd        = -1;          ///< Open i2c-dev file descriptor, -1 if closed.
    mutable int _lastError = 0;           ///< errno of the last failed operation (0: none).

    static constexpr int TimeoutMs = 100; ///< Default per-transaction bus timeout.
    static constexpr int Attempts  = 3;   ///< Default total attempts per operation.
    static constexpr int RetryMs   = 2;   ///< Pause between attempts.
};
