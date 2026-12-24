#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "I2cDevice.h"
#include "LontiumConfig.h"
#include "LontiumHealth.h"
#include "Lt8619c.h"
#include "StatusInfo.h"

/**
 * @brief Driver for one Lontium LT8619C HDMI-to-LVDS converter.
 *
 * Runs the vendor SDK configuration sequence (U5 / Keil reference) through
 * the internal I2cDevice (default 7-bit address 0x32). The chip has three
 * register banks (0x00 / 0x60 / 0x80), selected through 0xFF.
 *
 * @note Owns the I2C file descriptor: movable, not copyable.
 */
class LontiumDevice
{
public:
    /**
     * @brief HPD (Hot Plug Detect) state to the HDMI source.
     */
    enum class Value
    {
        OFF = 0, ///< Deassert HPD: the source sees no sink.
        ON  = 1  ///< Assert HPD: the source sees the sink.
    };

    /**
     * @brief I2C access profile of a device instance.
     */
    enum class ProbeMode
    {
        Full, ///< 100 ms bus timeout, 3 attempts per operation (default).
        Probe ///< GetStatusInfo() uses a separate bus instance with the same
              ///< 100 ms / 3 attempts profile (see I2cDevice for why a faster
              ///< profile is not usable).
    };

    /**
     * @brief Tier of the resident 65-register health set.
     *
     * The resident poll loop reads the full set once at startup, then one
     * tier per 500 ms cycle and merges it into its cached snapshot:
     *  - Fast: live link, timing, PLL bits, and chip ID every cycle;
     *  - Medium: sticky event latches and AFIFO status every 10th cycle
     *    (5 s), read with 2-of-3 verification;
     *  - Slow: config invariants and static/calibration registers every
     *    20th cycle (10 s), read with 2-of-3 verification.
     */
    enum class SnapshotTier
    {
        Fast,
        Medium,
        Slow
    };

    // Bounded ceilings for the chip condition-waits (see WaitFor). None are
    // infinite; the slowest (a full link coming up from a cold reset) stays
    // well under a minute. Hitting a cap is a clear failure the caller
    // escalates on — never a blind "waited N seconds, moving on".
    static constexpr int ClkDetWaitMs    = 10000; ///< TMDS clock present (0x43.7)
    static constexpr int StableGateMs    = 10000; ///< unified stability gate budget (0x44.3 AND 0x13.0 together)
    static constexpr int StableConsec    = 4;     ///< consecutive stable gate polls required
    static constexpr int StablePollMs    = 100;   ///< gate poll interval
    static constexpr int TxFixSettleMs   = 300;   ///< settle after the gate, before the first TX write
    static constexpr int LvdsLockWaitMs  = 3000;  ///< LVDS PLL lock (0x87.5), with reset kicks
    static constexpr int HpdRelockWaitMs = 15000; ///< source re-lock after HPD re-assert
    static constexpr int SettleWaitMs    = 10000; ///< default one-shot settle budget (--check uses 5 s per device)

    /**
     * @brief Opens the LT8619C on the given I2C device.
     *
     * @param device  I2C device path, for example @c "/dev/i2c-2".
     * @param config  LVDS output configuration used by LvdsInit().
     * @param addr    7-bit I2C slave address of the chip (default 0x32).
     * @param mode    I2C access profile (default: full). In Probe mode,
     *                GetStatusInfo() uses a separate bus instance.
     * @throws std::system_error if the device cannot be opened, the target
     *         address cannot be set, or the bus timeout cannot be set.
     */
    explicit LontiumDevice (const std::string &device, const LontiumConfig &config, uint8_t addr = 0x32, ProbeMode mode = ProbeMode::Full);

    LontiumDevice (const LontiumDevice &)            = delete;
    LontiumDevice &operator= (const LontiumDevice &) = delete;

    ~LontiumDevice () = default;

    LontiumDevice (LontiumDevice &&) noexcept            = default;
    LontiumDevice &operator= (LontiumDevice &&) noexcept = default;

    /**
     * @brief Reads the full input video status of the chip.
     *
     * NACK-tolerant: each failure increments StatusInfo::failedReads (up to
     * 17 units: 10 in bank 0x60, 7 in bank 0x80) instead of throwing; all 17
     * failed marks the device unreachable. verified reads each register
     * 2-of-3 and counts an unstable value in corruptReads (one-shot
     * diagnostics only, not the 500 ms poll loop).
     *
     * @param verified Read each register 2-3 times and take the majority.
     * @return Status snapshot. @c readsValid is true only if all reads
     *         succeeded and passed verification.
     * @note Leaves the chip on the default bank (0x00).
     */
    [[nodiscard]] StatusInfo GetStatusInfo (bool verified = false) const;

    /**
     * @brief Reads the input status after a bounded wait for a stable,
     *        synced input (ClkStable 0x44.3 and HsyncDet 0x13.0).
     *
     * One-shot diagnostic form of GetStatusInfo(): avoids reporting a
     * still-settling counter as a valid timing. Instant on a stable link.
     *
     * @param settleTimeoutMs Settle budget (default SettleWaitMs; --check
     *        passes 5000 so two devices fit S11's check timeout).
     * @return Status snapshot; clockStable reflects whether it settled.
     */
    [[nodiscard]] StatusInfo GetStatusInfoSettled (int settleTimeoutMs = SettleWaitMs) const;

    /**
     * @brief Reads a NACK-tolerant snapshot of all health-relevant registers.
     *
     * Reads the full 65-register set (51 bank-0x60 + 14 bank-0x80). Each
     * failed read increments HealthSnapshot::failedReads instead of
     * throwing; a silent chip yields failedReads == kHealthReadsFailed.
     * verified reads each register 2-of-3; unstable registers increment
     * corruptReads (one-shot diagnostics only).
     *
     * @return Snapshot; readsValid only if every read succeeded and passed
     *         verification.
     * @note Leaves the chip on the default bank (0x00).
     */
    [[nodiscard]] HealthSnapshot GetHealthSnapshot (bool verified = false) const;

    /**
     * @brief Reads one tier of the health register set (resident poll path).
     *
     * Medium and Slow use 2-of-3 verified reads so a bit flip cannot poison
     * the cache; Fast uses single reads (20 registers per cycle).
     * @param tier Tier to read (see SnapshotTier).
     * @return Snapshot with only the tier registers; read counters refer to
     *         this tier only.
     * @note Leaves the chip on the default bank (0x00).
     */
    [[nodiscard]] HealthSnapshot GetHealthSnapshotTier (SnapshotTier tier) const;

    /**
     * @brief Reads back the internal EDID shadow (C62 read path).
     *
     * Reads the 256 B blob from 0x90 in 63-byte chunks (re-setting 0x8F
     * before each) and restores 0x8E to its saved value, or the DDC 0x60
     * default if it could not be read. NACK-tolerant: a silent chip returns
     * false, not an exception.
     *
     * @param out      Receives 256 B on success.
     * @param verified Require each chunk to be stable (2-of-3).
     * @return false on any NACK or unstable verified chunk; out is cleared.
     */
    [[nodiscard]] bool ReadEdidShadow (std::vector<uint8_t> &out, bool verified = false) const;

    /**
     * @brief The I2C bus used for status polling: the probe bus in Probe
     *       mode, the main bus otherwise.
     *
     * The recoverer reads the errno from this bus (EACCES = NACK,
     * ETIMEDOUT = hung bus) when a chip goes unreachable.
     */
    [[nodiscard]] const I2cDevice &StatusBus () const
    {
        return statusBus();
    }

    /**
     * @brief Enables the internal TX test pattern generator (T2).
     *
     * Switches the TX video source to the generator (0x60:0x74 bit3) and
     * selects the pattern (0x60:0x75). Test function, not a fix.
     *
     * @param type Pattern type, bits 5:3 of 0x75 (0..7).
     */
    void TestPatternEnable (uint8_t type = 0) const;

    /**
     * @brief Disables the internal test pattern generator.
     *
     * Restores the TX video source to the HDMI RX (0x60:0x74 bit3 = 0).
     */
    void TestPatternDisable () const;

    /**
     * @brief Reads the pattern/monitor status register (0x60:0x4F).
     *
     * The pattern-monitor counters (VT, HT, DE, data) show whether the
     * generated pattern leaves the TX path with the expected timing.
     */
    [[nodiscard]] uint8_t PatternMonitorFlags () const;

    /**
     * @brief Sweeps the per-lane receive equalizer index (T3).
     *
     * For each data lane (0x80:0x2D/2E/2F) sweeps indices 0..15 (50 ms
     * settle), keeps the best-ranked index, or restores the original on a
     * flat score, then runs LockDetect() to converge the PLLs.
     *
     * @return Sum of kept indices (0..48), or -1 if no lane produced a lock
     *         or the final LockDetect() failed.
     */
    [[nodiscard]] int SweepEq () const;

    /**
     * @brief Pulses only the LVDS PLL reset (T4): 0x60:0x0E bit1 0xFD ->
     *        0xFF after 50 ms, with no RX-side or lock-detect pulses.
     */
    void SoftResetPlls () const;

    /**
     * @brief Checks the chip identity against the LT8619C signature.
     *
     * @return true if the CHIP_ID registers (bank 0x60, 0x00-0x02) read
     *         0x16 0x04 0xB0, false otherwise.
     */
    [[nodiscard]] bool CheckChipId () const;

    /**
     * @brief Runs the fixed 6-stage soft reset of the HDMI receiver path.
     *
     * The RX PLL, CDR0-2, phase interpolators and RX logic enter and leave
     * reset in vendor order; peripheral modules stay untouched.
     *
     * @note Takes about 100 ms of fixed delays; the receiver is unusable
     *       while it runs.
     */
    void RxReset () const;

    /**
     * @brief Kicks only the LVDS PLL (0x60:0x0E: 0xFD -> 0xFF) and polls
     *        LVDSPLL_LOCK_OUT (0x80:0x87) for up to LvdsLockWaitMs in 1 s
     *        sub-windows, re-kicking on a miss.
     * @return true if the LVDS PLL reports lock; lock loss does not throw.
     */
    [[nodiscard]] bool LockDetect () const;

    /**
     * @brief Bounded poll: call @p isReady every @p intervalMs until it
     *        returns true or @p timeoutMs elapses.
     *
     * A throw (NACK) means "not ready yet". On the cap it returns false; the
     * caller decides the reaction.
     *
     * @param isReady     Condition; may throw.
     * @param timeoutMs   Total budget in milliseconds (must be > 0).
     * @param intervalMs  Poll period in milliseconds.
     */
    static bool WaitFor (const std::function<bool()> &isReady, int timeoutMs, int intervalMs);

    // Testable register-sequence cores (pure: driven by read/write
    // callables; no I2C, no bank selection, no device lock).
    using RegRead  = std::function<uint8_t (uint8_t)>;
    using RegWrite = std::function<void (uint8_t, uint8_t)>;

    // Pulses only the LVDS PLL (0x0E bit1): the field-proven kick from the
    // reference firmware. The RX side (0x09/0x0A) must stay untouched.
    static void KickPllsCore (const RegWrite &write);

    // Unified stability gate: ClkStable (0x44.3) AND HsyncDet (0x13.0) must
    // both be up in the SAME poll for `consecutive` polls; one sample can be
    // a transient of a still-settling source.
    [[nodiscard]] static bool StableGate (const RegRead &read, const int timeoutMs, const int intervalMs, const int consecutive);

    /**
     * @brief Soft re-lock: reset the RX side only, then wait for the RX
     *        lock bit to return. No HPD cycle, no LVDS re-init, and no
     *        config rewrite, so the panel keeps displaying.
     * @param timeoutMs  How long to wait for the RX lock.
     * @return true if the RX lock returns within the timeout.
     */
    [[nodiscard]] bool SoftRelock (int timeoutMs) const;

    /**
     * @brief Configures the LVDS output path after the input stabilizes.
     *
     * Writes system clocking, waits bounded for ClkDet, then for the
     * unified stability gate (StableConsec polls), settles TxFixSettleMs,
     * and applies LVDS PLL, TX lane and bus-width settings from config.
     *
     * @throws std::runtime_error if the TMDS clock does not appear within
     *         ClkDetWaitMs or the stability gate fails within StableGateMs.
     * @throws std::system_error on a failed I2C access.
     */
    void LvdsInit () const;

    /**
     * @brief Final LVDS reset sequence: gates/restores the TX module clock
     *        and resets the TX clock generator (0x60:0x0E bit0) and LVDS TX
     *        controller (0x60:0x0D bit2) for 5 ms, leaving the PLL running.
     *        Renables register clocks without HDCP (unsupported: protected
     *        sources show black by design).
     */
    void LvdsSoftReset () const;

    /**
     * @brief Aligns output sync polarities with the input.
     *
     * Keep policy: no-op (0x05 is never written). Auto policy: compares
     * detected 0x80:0x17 with 0x05 and XOR-toggles adjustment bits; an
     * absolute set would invert the correct output again on every re-init.
     * Idempotent.
     */
    void AdjustSyncPolarity () const;

    /**
     * @brief Asserts or deasserts the HPD line to the HDMI source.
     *
     * @param value HPD state to apply (software HPD bit, 0x80:0x06).
     */
    void SetHPD (Value value) const;

    /**
     * @brief Clears sticky event latches (0x60:0x40/41/42/44) through the
     *        INT_CLR registers (0x38/39/3A/3C), so the recovery episode's
     *        latches do not look like new events to the health monitor.
     */
    void ClearEventLatches () const;

    /**
     * @brief Loads an EDID blob into the chip's shadow ROM served over DDC.
     *
     * Writes 63-byte chunks (i2c-dev 64 B message limit), re-setting the
     * shadow pointer 0x80:0x8F before each, and restores 0x80:0x8E on exit
     * including failure.
     *
     * @param values 128 B base + 128 B Lontium secondary block (vendor
     *        blobs verbatim, see App.cpp edidMap).
     * @throws std::invalid_argument if larger than 256 B (checked before
     *         any chip access).
     * @throws std::system_error on I2C failure, after 0x8E is restored.
     */
    void SetEDID (const std::vector<uint8_t> &values) const;

    /**
     * @brief Configures the color space converter for the detected input
     *        (AVI info 0x80:0x71): YCbCr enables CSC and conversion with the
     *        configured matrix; RGB only ungates the CSC core clock.
     */
    void ColorConfig () const;

    /**
     * @brief Full initialization: chip ID check, HPD/EDID handshake,
     *        RxReset, LvdsInit, then CompleteVideoPath() (LockDetect,
     *        LvdsSoftReset, AdjustSyncPolarity, ColorConfig).
     *
     * @param edid EDID blob to load into the shadow ROM.
     * @return LockDetect() verdict (a non-locked PLL is a warning).
     * @throws std::runtime_error on a chip ID mismatch, missing TMDS clock
     *         within ClkDetWaitMs, or stability gate failure within
     *         StableGateMs.
     * @throws std::system_error on a failed I2C access.
     */
    [[nodiscard]] bool Init (const std::vector<uint8_t> &edid) const;

    /**
     * @brief Re-establishes a degraded link in place: RxReset, LvdsInit,
     *        then CompleteVideoPath().
     *
     * @param rebuildOnGateFail true: continue with TX configuration after a
     *        failed stability gate (forced rebuild); false: throw. A missing
     *        TMDS clock always aborts.
     * @return LockDetect() verdict (false is a failed re-init).
     * @throws std::runtime_error / std::system_error as in Init().
     */
    bool Recover (bool rebuildOnGateFail = false) const;

    /**
     * @brief Re-negotiates with the source: RenegotiateHpd(edid), RxReset,
     *        LvdsInit, CompleteVideoPath(). A missing source is a warning,
     *        not an exception.
     *
     * @param edid EDID blob to reload into the shadow ROM.
     * @return LockDetect() verdict; false if the source is missing or the
     *         wait timed out.
     * @throws std::system_error on a failed I2C access.
     */
    bool RecoverLink (const std::vector<uint8_t> &edid) const;

    /**
     * @brief Re-offers EDID through a full HPD cycle: deassert, 300 ms, EDID
     *        load, assert, 500 ms, bounded wait (HpdRelockWaitMs; a miss is
     *        only a warning). Used by Init(), RecoverLink() and the recoverer.
     */
    void RenegotiateHpd (const std::vector<uint8_t> &edid) const;

private:
    /**
     * @brief Common tail: LockDetect, LvdsSoftReset, AdjustSyncPolarity,
     *        ColorConfig, ClearEventLatches.
     * @param warnOnNoLock Log the Init-specific warning if not locked.
     */
    [[nodiscard]] bool CompleteVideoPath (bool warnOnNoLock = false) const;

    /**
     * @brief Reads one set of health registers into a snapshot (shared by
     *        full and tiered reads); restores the default bank on exit.
     */
    [[nodiscard]] HealthSnapshot ReadHealthRegisters (
            const uint8_t *rxtx,
            size_t         rxtxCount,
            const uint8_t *hdmi,
            size_t         hdmiCount,
            bool           verified
    ) const;

    /**
     * @brief LvdsInit() reporting a missing input in @p failure instead of
     *        throwing; leaves the default bank on failure.
     *
     * @param failure           Receives the description (maybe null).
     * @param rebuildOnGateFail Continue with TX configuration on a gate
     *                          failure (forced rebuild).
     * @return true if the input stabilized and the output is configured.
     */
    [[nodiscard]] bool LvdsInitTolerant (std::string *failure, bool rebuildOnGateFail = false) const;

    /**
     * @brief Selects the register bank of the chip.
     *
     * @param bank Bank to select through the 0xFF bank selector register.
     * @throws std::system_error on a failed I2C write.
     */
    void SelectBank (Lt8619c::Bank bank) const;

    /**
     * @brief Sets or clears @p bits in a register in the currently selected bank.
     *
     * Read-modify-write: reads @p reg, then writes it with the mask applied.
     * @throws std::system_error on a failed I2C read or write.
     */
    void ModifyReg (uint8_t reg, uint8_t bits, bool enable) const;

    /**
     * @brief Surgical LVDS PLL pulse (0x60:0x0E bit1: 0xFD -> 0xFF); no RX
     *        (0x60:0x09) or lock-detect (0x60:0x0A) pulses.
     */
    void KickPlls () const;

    /**
     * @brief Returns the I2C bus used for the status polling path.
     *
     * The probe bus in Probe mode, the full bus otherwise.
     */
    [[nodiscard]] const I2cDevice &statusBus () const;

    /// Reads a register; nullopt instead of throwing on failure.

    [[nodiscard]] std::optional<uint8_t> TolerantRead (uint8_t reg) const;

    /**
     * @brief Integrity-checked read: two reads must match (a third read
     *        resolves a 2-of-3 majority); otherwise @p corrupt is set.
     */
    [[nodiscard]] std::optional<uint8_t> TolerantReadVerified (uint8_t reg, bool *corrupt) const;

    /// Reads a burst of @p len registers from @p reg; nullopt on failure.

    [[nodiscard]] std::optional<std::vector<uint8_t>> TolerantReadRegs (uint8_t reg, size_t len) const;

    /**
     * @brief Integrity-checked burst read (2-of-3 majority per chunk).
     * @return The register bytes, or nullptr on failure.
     */
    [[nodiscard]] std::optional<std::vector<uint8_t>> TolerantReadRegsVerified (uint8_t reg, size_t len, bool *corrupt) const;

    /// Writes a register; returns false instead of throwing on failure.

    [[nodiscard]] bool TolerantWrite (uint8_t reg, uint8_t value) const;

    /// Selects a bank; returns false instead of throwing on failure.

    [[nodiscard]] bool TolerantSelect (Lt8619c::Bank bank) const;

    std::string              _lockPath; ///< Per-chip lock file across processes (bank select is global chip state).
    I2cDevice                _i2c;      ///< I2C bus access to the chip (100 ms, 3 attempts).
    std::optional<I2cDevice> _probe;    ///< Dedicated status-polling bus, Probe mode only (separate fd, same adapter).
    LontiumConfig            _config;   ///< LVDS output configuration used by LvdsInit().
};
