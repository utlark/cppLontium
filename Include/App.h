#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "LontiumConfig.h"

/**
 * @brief Command-line application. Parses the options and runs the selected
 *        work mode on the LT8619C devices.
 */
class App
{
public:
    /**
     * @brief Work mode selected on the command line.
     */
    enum class WorkMode
    {
        Init        = 0x00, ///< Initialize the devices: EDID load and full config.
        Info        = 0x01, ///< Print the input video status of the devices.
        Recover     = 0x02, ///< Monitor link health and recover on degradation.
        Check       = 0x03, ///< One-shot health check with a numeric exit code.
        Test        = 0x04, ///< Built-in self test (quick or deep).
        Dump        = 0x05, ///< Dump the raw health registers for field diagnostics.
        RecoverOnce = 0x06  ///< One-shot chip-side re-init (RxReset + LVDS init) without HPD, EDID or the reset GPIO.
    };

    /**
     * @brief Parsed command-line configuration.
     */
    struct Config
    {
        WorkMode workMode = WorkMode::Init;                                        ///< Selected work mode.

        bool                     version = false;                                  ///< Print the version and exit (from --version).
        std::string              help;                                             ///< Print usage and exit (from --help).
        std::string              resetPin  = "154";                                ///< GPIO pin that drives the chip reset.
        std::string              heartbeat = "/var/run/lontium-recover.heartbeat"; ///< Recover: heartbeat file path, written every poll cycle.
        std::string              edid      = "1920x1080";                          ///< EDID variant name.
        std::vector<uint8_t>     edidData;                                         ///< EDID bytes for the selected variant.
        std::vector<std::string> devices;                                          ///< I2C device paths.
        std::string              testLevel;                                        ///< Test: quick or deep.

        int recoverWindowSec = 10;                                                 ///< Recover: rate-limit window in seconds.
        int recoverMax       = 3;                                                  ///< Recover: maximum recoveries per window.

        LontiumConfig lontiumConfig;                                               ///< LVDS output configuration.
    };

    /**
     * @brief Parses the command line into a configuration.
     *
     * @throws std::invalid_argument on a missing option, an unknown option
     *         value, or an out-of-range value.
     */
    [[nodiscard]] static Config Parse (int argc, char **argv);

    /**
     * @brief Parses the command line into the configuration.
     *
     * @param argc Argument count.
     * @param argv Argument values.
     * @throws std::invalid_argument on a missing option, an unknown option
     *         value, or an out-of-range value.
     */
    App (int argc, char **argv);

    /**
     * @brief Runs the selected work mode.
     *
     * @return 0 on success (including --help, which prints the usage
     *         first), 1 on failure, 2 if initialization completed without
     *         the LVDS PLL lock. For --info and --dump: 0 ok, 1 read/open
     *         error. For --check: 0 healthy, 1 degraded, 2 unreachable.
     *         For --test: 0 pass, 1 failure, 2 unreachable.
     */
    [[nodiscard]] int Run () const;

private:
    /**
     * @brief Initializes all devices: reset pulse, EDID load, full config.
     *
     * Pulses the reset GPIO low for 250 ms (leaving it high and exported)
     * and runs LontiumDevice::Init() on each device.
     *
     * @return 0 if every device reports the LVDS PLL lock, 1 if a device
     *         or the bus fails initialization, 2 if at least one device
     *         completes initialization without the lock.
     */
    [[nodiscard]] int WorkInit () const;
    [[nodiscard]] int WorkRecoverOnce () const;

    /**
     * @brief Prints the input video status of each configured device.
     *
     * @return 0 if every device's status reads were valid, 1 if any device
     *         threw an error or returned invalid reads.
     */
    [[nodiscard]] int WorkInfo () const;

    /**
     * @brief One-shot health check of each device.
     *
     * Prints one line per device (ok, degraded, or unreachable) and
     * aggregates the result into the exit code. Each device settles for at
     * most 5 s so a two-device check stays inside S11's per-attempt timeout.
     *
     * @return 0 if every device answers and reports the RX PLL lock, 1 if
     *         at least one device is degraded (partial read failures, no
     *         RX or LVDS lock, or a Degraded-or-worse finding), 2 if at
     *         least one device is unreachable (all 65 health reads failed,
     *         or the I2C bus is unavailable).
     */
    [[nodiscard]] int WorkCheck () const;

    /**
     * @brief Dumps the raw health registers of every device.
     *
     * Prints one line per read register in address order, then a decoded
     * block: kHz, VTIME, H/V totals, the one-shot findings, and the
     * failed-read count. For field diagnostics only.
     *
     * @return 0 if every device's snapshot and live status reads were valid,
     *         1 if any device threw an error or had invalid/corrupt reads.
     */
    [[nodiscard]] int WorkDump () const;

    /**
     * @brief Runs the built-in self test on each device.
     *
     * The quick test (read-only) checks the chip ID, the config invariants
     * against a fresh health snapshot, and the EDID shadow content. The
     * deep test adds the pattern generator round-trip, the per-lane EQ
     * sweep (informational; it does not affect the exit code), and a PLL
     * soft-reset re-lock.
     *
     * @return 0 if every test passed, 1 if at least one failed, 2 if at
     *         least one device was unreachable.
     */
    [[nodiscard]] int WorkTest () const;

    Config _config; ///< Parsed command-line configuration.
};
