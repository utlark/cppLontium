#pragma once

#include <chrono>
#include <string>

/**
 * @brief Sysfs GPIO wrapper for one pin.
 *
 * Exports the pin in /sys/class/gpio if it is not exported yet, sets its
 * direction and initial level, and leaves the pin exported on teardown. The
 * boot init and the resident recoverer can then reuse the same exported pin
 * without a re-export glitch.
 */
class GpioDevice
{
public:
    /**
     * @brief GPIO output level.
     */
    enum class Value
    {
        LOW  = 0,
        HIGH = 1
    };

    /**
     * @brief GPIO pin direction.
     */
    enum class Direction
    {
        IN  = 0,
        OUT = 1
    };

    /**
     * @brief Exports the pin if needed and ensures direction and level.
     *
     * An already exported pin with the requested direction and level is used
     * as is; the pin is left exported on teardown.
     *
     * @param pin       GPIO pin as a decimal string.
     * @param direction Pin direction (default output).
     * @param value     Initial level (default low).
     * @throws std::runtime_error if a sysfs file cannot be opened or written.
     */
    explicit GpioDevice (std::string pin, Direction direction = Direction::OUT, Value value = Value::LOW);

    // A pin is one hardware resource. A copy or move would manage the same pin twice.
    GpioDevice (const GpioDevice &)            = delete;
    GpioDevice &operator= (const GpioDevice &) = delete;
    GpioDevice (GpioDevice &&)                 = delete;
    GpioDevice &operator= (GpioDevice &&)      = delete;

    /**
     * @brief Drives the pin to the given level, then waits for it to settle.
     *
     * @param value Level to apply.
     * @throws std::runtime_error if the sysfs value file cannot be written.
     */
    void SetValue (Value value) const;

    /**
     * @brief Drives an explicit reset pulse: pin low for the given
     *        duration, then high.
     *
     * The pulse width is a parameter, not a side effect of the settle
     * pauses in SetValue().
     *
     * @param low Low phase duration.
     * @throws std::runtime_error if the sysfs value file cannot be written.
     */
    void PulseLow (std::chrono::milliseconds low) const;

private:
    static constexpr int SettleMs = 150; ///< Settling pause after each sysfs write.

    std::string _pin;                    ///< GPIO pin number.

    /**
     * @brief Writes a string to a sysfs file, throwing on failure.
     * @param path File path.
     * @param data Data to write.
     * @throws std::runtime_error if the file cannot be opened or written.
     */
    static void WriteFile (const std::string &path, const std::string &data);

    /**
     * @brief Reads a sysfs file and trims trailing whitespace.
     * @param path File path.
     * @return File contents, or an empty string if it cannot be read.
     */
    [[nodiscard]] static std::string ReadFile (const std::string &path);

    /**
     * @brief Creates the pin's sysfs directory if it does not exist yet.
     */
    void Export () const;

    /**
     * @brief Sets the pin direction in sysfs.
     * @param direction Direction to apply.
     */
    void SetDirection (Direction direction = Direction::IN) const;
};
