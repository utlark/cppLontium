#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "LontiumConfig.h"
#include "StatusInfo.h"

/**
 * @brief Health-monitoring types for the LT8619C: the snapshot read by
 *        LontiumDevice::GetHealthSnapshot() and the check engine.
 *        The key is (bank << 8) | register; K60(0x43) != K80(0x43).
 */

/// Snapshot key for a bank-0x60 (RX/TX) register.
constexpr auto K60 (const uint8_t reg) -> uint16_t
{
    return 0x6000u | reg;
}

/// Snapshot key for a bank-0x80 (HDMI RX) register.
constexpr auto K80 (const uint8_t reg) -> uint16_t
{
    return 0x8000u | reg;
}

/**
 * @brief NACK-tolerant snapshot of the health-relevant chip registers.
 *        A failed read increments failedReads; a missing key means
 *        "unknown", and Evaluate() ignores an invalid snapshot (debounce
 *        stays frozen).
 */
struct HealthSnapshot
{
    std::map<uint16_t, uint8_t> regs;                 ///< Read registers, keyed (bank << 8) | reg
    size_t                      failedReads  = 0;     ///< Failed reads in this snapshot (NACK or bus error)
    size_t                      corruptReads = 0;     ///< Integrity failures (verified mode: unstable value)
    size_t                      totalReads   = 0;     ///< Registers attempted
    bool                        readsValid   = false; ///< True iff failedReads == 0 and corruptReads == 0

    /// The register was read successfully.
    [[nodiscard]] bool Has (const uint16_t key) const
    {
        return regs.find(key) != regs.end();
    }

    /// The register value, or 0 if the register was not read.
    [[nodiscard]] uint8_t Get (const uint16_t key) const
    {
        const auto it = regs.find(key);
        return it == regs.end() ? 0 : it->second;
    }

    /// 19-bit input TMDS clock frequency, kHz (0x80:0x44-0x46); 0 if any byte is missing.
    [[nodiscard]] uint32_t FreqKhz () const
    {
        if (!Has(K80(0x44)) || !Has(K80(0x45)) || !Has(K80(0x46)))
            return 0;
        return ((Get(K80(0x44)) & 0x07u) << 16) | ((Get(K80(0x45)) & 0xFFu) << 8) | (Get(K80(0x46)) & 0xFFu);
    }

    /// Total pixels per line (0x60:0x1E/0x1F); 0 if any byte is missing.
    [[nodiscard]] uint16_t HTotal () const
    {
        if (!Has(K60(0x1E)) || !Has(K60(0x1F)))
            return 0;
        return static_cast<uint16_t>(static_cast<uint16_t>(Get(K60(0x1E))) << 8 | Get(K60(0x1F)));
    }

    /// Total lines per frame (0x60:0x1C/0x1D); 0 if any byte is missing.
    [[nodiscard]] uint16_t VTotal () const
    {
        if (!Has(K60(0x1C)) || !Has(K60(0x1D)))
            return 0;
        return static_cast<uint16_t>((static_cast<uint16_t>(Get(K60(0x1C)) & 0x0F) << 8) | Get(K60(0x1D)));
    }

    /// 24-bit VTIME value (0x60:0x10-0x12); 0 if any byte is missing.
    [[nodiscard]] uint32_t VTimeRaw () const
    {
        if (!Has(K60(0x10)) || !Has(K60(0x11)) || !Has(K60(0x12)))
            return 0;
        return static_cast<uint32_t>(Get(K60(0x10))) << 16
             | static_cast<uint32_t>(Get(K60(0x11))) << 8
             | static_cast<uint32_t>(Get(K60(0x12)));
    }

    /// Every read failed: the device is unreachable.
    [[nodiscard]] bool AllFailed () const
    {
        return totalReads > 0 && failedReads == totalReads;
    }
};

/// failedReads value of a completely unreachable device (65 registers:
/// 51 bank-0x60 + 14 bank-0x80).
inline constexpr size_t kHealthReadsFailed = 65;

/// One expected-register invariant: (read & mask) must equal (value & mask).
/// A mask of 0 means the register is not checked.
struct ExpectedReg
{
    uint8_t mask  = 0xFF;
    uint8_t value = 0x00;

    friend bool operator== (const ExpectedReg &a, const ExpectedReg &b)
    {
        return a.mask == b.mask && a.value == b.value;
    }
};

/**
 * @brief Expected values for every register init writes (C50), from the
 *        LVDS config and snapshot AVI color format (0x80:0x71).
 */
[[nodiscard]] std::map<uint16_t, ExpectedReg> ExpectedInvariants (const HealthSnapshot &snap, const LontiumConfig &cfg);

/**
 * @brief The invariant violations present in the snapshot.
 *
 * One line per violated register, for example
 * "0x60:A0: expected 0x18, got 0x10". Empty if the snapshot matches every
 * invariant.
 */
[[nodiscard]] std::vector<std::string> CheckInvariants (const HealthSnapshot &snap, const LontiumConfig &cfg);

/// The chip answers with the LT8619C ID (0x16 0x04 0xB0).
[[nodiscard]] bool ChipIdOk (const HealthSnapshot &snap);

/// The link carries video: RX and LVDS PLL are both locked.
[[nodiscard]] bool LinkUp (const HealthSnapshot &snap);

/// Number of bytes that differ between an EDID read-back and the expected
/// blob. A length difference counts the missing bytes.
[[nodiscard]] size_t CompareEdid (const std::vector<uint8_t> &read, const std::vector<uint8_t> &expected);

/**
 * @brief Plausibility gate for a measured timing (guards NACK-free corrupt
 *        reads): active/total ranges, blanking inside totals, 10..300 Hz.
 */
[[nodiscard]] bool TimingPlausible (const StatusInfo &status);

/**
 * @brief Cross-checks status-path timing against the snapshot (separate
 *        I2C reads): false on mismatch, source mode change or missing key.
 */
[[nodiscard]] bool TimingMatchesSnapshot (const StatusInfo &status, const HealthSnapshot &snap);

/**
 * @brief Why a snapshot is internally inconsistent (empty if consistent):
 *        impossible combinations such as RX lock with out-of-range clock or
 *        totals, the signature of a corrupted read (C04). Chip ID and
 *        invariants are covered by C01 and C50.
 */
[[nodiscard]] std::string SnapshotConsistencyIssue (const HealthSnapshot &snap);

/// Convenience wrapper: SnapshotConsistencyIssue() is empty.
[[nodiscard]] bool SnapshotConsistent (const HealthSnapshot &snap);

/**
 * @brief How a check result affects the recovery state machine.
 *
 * Log: logged only. Warn: logged and shown in --check/--info detail.
 * Degraded: sets the device degraded state (recovery ladder). Recover:
 * immediate escalation of the recovery ladder.
 */
enum class Severity
{
    Log = 0,
    Warn,
    Degraded,
    Recover
};

/**
 * @brief One active check result.
 */
struct Finding
{
    std::string id;                       ///< Check id ("C01".."C62").
    Severity    severity = Severity::Log; ///< Reaction class.
    std::string message;                  ///< Human-readable detail.
};

/// The finding with the highest severity >= Degraded, or nullptr if the
/// snapshot is healthy. On a severity tie the first finding in priority
/// order wins.
[[nodiscard]] const Finding *WorstDegraded (const std::vector<Finding> &findings);

/**
 * @brief Clock source, injectable for tests.
 */
using NowFn = std::function<std::chrono::steady_clock::time_point()>;

/**
 * @brief Stateful check engine for one LT8619C.
 *
 * A check fires after N consecutive violations (immediately with debounce
 * off). Baseline (kHz, H/V totals, VTIME, VCO) is seeded from the first
 * valid, RX-locked, stable snapshot. An invalid partial-NACK snapshot is
 * ignored and the debounce stays frozen. ResetAfterReinit() clears check
 * state and re-seeds the baseline only from a valid, RX-locked, stable
 * snapshot; otherwise the old baseline is kept.
 */
class HealthMonitor
{
public:
    /**
     * @param config   LVDS output configuration (defines the expected
     *                 invariant values).
     * @param debounce True: per-check debounce. False: fire immediately
     *                 (one-shot --check).
     * @param now      Clock source (default: steady_clock; tests inject a
     *                 controllable clock).
     */
    explicit HealthMonitor (const LontiumConfig &config, bool debounce = true, NowFn now = [] { return std::chrono::steady_clock::now(); });

    /**
     * @brief Which checks Evaluate() runs.
     *
     * Full runs all 26 checks for --check/--dump/--test and tests. Resident
     * runs only the checks that can feed the recovery state machine
     * (Degraded/Recover findings and the format-change latch); the
     * Warn/Log-only diagnostics stay available in Full.
     */
    enum class EvaluationScope
    {
        Full,
        Resident
    };

    /**
     * @brief Evaluates the snapshot against the checks in @p scope.
     *
     * @return The active findings in fixed priority order: C01 first, then
     *         the input, PLL, video, and drift groups.
     */
    [[nodiscard]] std::vector<Finding> Evaluate (const HealthSnapshot &snap, EvaluationScope scope = EvaluationScope::Full);

    /// A format change (H/V total shift) waits for the caller.
    [[nodiscard]] bool FormatChangePending () const
    {
        return _formatChangePending;
    }

    /// The caller consumed the format change and re-applied the config.
    void ConsumeFormatChange ()
    {
        _formatChangePending = false;
    }

    /**
     * @brief Accepts the current format as the new baseline.
     *
     * The recoverer calls this after it consumes a format change and
     * re-applies the color configuration. The new kHz, H total, and V total
     * (and frame period, when measurable) become the reference, so C31 and
     * C16b stop firing on the accepted format.
     */
    void AcceptFormat (const HealthSnapshot &snap);

    /// Clears all per-check state after a recovery or re-init. Re-seeds the
    /// baseline from the snapshot only if it shows signal present, RX lock
    /// and stable clock; a pre-lock, no-signal, settling or NACKed snapshot
    /// keeps the previous baseline.
    void ResetAfterReinit (const HealthSnapshot &snap);

private:
    /// Records the baseline (kHz, H/V totals, VTIME, VCO) from a fresh
    /// snapshot with signal, RX lock and stable clock. Called on the first
    /// such snapshot and after every ResetAfterReinit that has one.
    void seedBaseline (const HealthSnapshot &snap);

    /// Advances the debounce counter of a check. Returns true when the
    /// threshold is reached (immediately when debounce is disabled).
    bool bump (const std::string &id, int threshold);

    /// Drops the debounce counter of a check back to zero.
    void resetStreak (const std::string &id);

    /// Clears C50 and every critical-register streak.
    void resetC50Streaks ();

    /// Resets the streak when the violation is absent; otherwise advances it
    /// and returns true when the debounce threshold is reached.
    bool Debounced (const std::string &id, int threshold, bool violated);

    // Individual checks. Each inspects the snapshot and, when the debounced
    // violation threshold is reached, adds its finding to @p active.
    void        checkC01 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC04 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC10 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC11 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC12 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC13 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC14 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC15 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC16 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC17 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC20 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC21 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC22 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC23 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC24 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC30 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC31 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC32 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC33 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC34 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC40 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC41 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC42 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    void        checkC50 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    static void checkC60 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);
    static void checkC61 (const HealthSnapshot &snap, std::map<std::string, Finding> &active);

    LontiumConfig _config;
    bool          _debounce;
    NowFn         _now;

    bool     _baselineSeeded = false;
    uint32_t _baselineKhz    = 0; ///< input TMDS clock, kHz
    uint16_t _baselineHt     = 0; ///< horizontal total pixels
    uint16_t _baselineVt     = 0; ///< vertical total lines
    uint32_t _baselineVtime  = 0; ///< frame period, sys_clk cycles
    uint8_t  _baselineVco    = 0; ///< RX PLL VCO current set [5:0]

    std::map<std::string, int> _streaks;
    bool                       _formatChangePending = false;

    // C41: the VIC latch is sticky and clears only on reinit. A set latch is
    // reported once as a 0->1 edge, then muted until the latch clears.
    bool _vicLatchReported = false;

    // C40: lock-loss events. The loss latches are sticky and clear only on
    // reinit. Each latch bit is tracked separately: a new event is a 0->1
    // edge of that bit, and each edge records a timestamp in a 1-hour
    // rolling window.
    uint8_t                                            _lossLatchSeen = 0;
    std::vector<std::chrono::steady_clock::time_point> _lockLossTimes;
};
