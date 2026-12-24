#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "GpioDevice.h"
#include "LontiumConfig.h"
#include "LontiumDevice.h"
#include "LontiumHealth.h"

/**
 * @brief Monitors link health of one or more LT8619C devices and
 *        re-establishes a degraded link automatically.
 *
 * Polls each device every 500 ms with a per-device HealthMonitor. Reads 65
 * registers at startup / after recovery or format change; in steady state
 * merges the Fast tier every cycle, Medium every 10th (5 s) and Slow every
 * 20th (10 s), verified on Medium/Slow. The highest-severity finding >=
 * Degraded gives the reason (priority order breaks ties).
 *
 * A silent chip (all reads NACKed) is reported once per transition; after
 * 5 s of total silence the shared reset pulse re-inits every chip. Format
 * changes re-apply color config and become the new baseline. A chronically
 * degraded but locked link is left running after ChronicCap polls, with a
 * shared GPIO hard reset after ChronicHardResetCycles more (HardResetGapSec
 * apart). Every recovery re-seeds the monitor and verifies invariants and
 * the EDID shadow (one re-write on mismatch).
 *
 * Recoveries are rate-limited (recoverMax per window, MinRecoverGapSec
 * apart). After ReNegotiateAfter failures the next attempt re-negotiates
 * HPD/EDID; PersistCycles degraded polls count a recovery as failed; after
 * HardResetAfter failed re-negotiations a shared GPIO hard reset re-inits
 * all chips. A stalled LVDS output (TMDS + RX lock up, LVDS lock down) has
 * its own ladder: Recover x2, RecoverLink, HardReset (give up after
 * LvdsStallGiveUp). A lock loss with TMDS clock present tries a soft RX
 * re-lock first (MaxSoftRelocks misses escalate to full recovery). A source
 * appearing triggers a full reconfiguration.
 *
 * The heartbeat file (epoch + per-chip ok/degraded/unreachable) is
 * refreshed every poll, before each per-chip operation and inside a shared
 * reset pulse. SIGINT/SIGTERM logs a final per-chip status line.
 */
class LontiumRecoverer
{
public:
    /**
     * @brief Opens all devices and prepares the monitor state.
     *
     * @param devices       I2C device paths to monitor.
     * @param lontiumConfig LVDS output configuration.
     * @param edid          EDID blob for HPD/EDID re-negotiation.
     * @param recoverWindowSec Rate-limit window in seconds.
     * @param recoverMax       Maximum recoveries per window.
     * @param resetPin        Shared reset GPIO pin (--reset-pin).
     * @param heartbeatPath   Heartbeat file; empty disables it.
     * @throws std::runtime_error if no device can be opened.
     */
    LontiumRecoverer (
            const std::vector<std::string> &devices,
            const LontiumConfig            &lontiumConfig,
            const std::vector<uint8_t>     &edid,
            int                             recoverWindowSec,
            int                             recoverMax,
            std::string                     resetPin,
            std::string                     heartbeatPath
    );

    /**
     * @brief Runs the 500 ms monitor loop until SIGINT/SIGTERM; restores
     *        the default handlers on exit.
     */
    void Run ();

    /**
     * @brief Stall-escalation action for a chip whose input is alive but
     *        whose LVDS output does not lock.
     */
    enum class StallAction
    {
        None,        ///< No action.
        Recover,     ///< Full re-init (RX reset + LVDS re-config).
        RecoverLink, ///< Re-init plus an HPD/EDID re-negotiation.
        HardReset    ///< Shared GPIO reset and re-init of every chip.
    };

    /**
     * @brief Pure decision for the stalled-output escalation (unit-tested).
     *
     * @param stalled      TMDS + RX lock up, LVDS lock down.
     * @param stallCycles  Consecutive stalled polls.
     * @param threshold    Polls required before an action.
     * @param escalation   0-1 = Recover, 2 = RecoverLink, 3+ = HardReset.
     * @param rateLimited  Shared rate limits currently forbid an action.
     */
    static StallAction DecideStallAction (
            bool stalled,
            int  stallCycles,
            int  threshold,
            int  escalation,
            bool rateLimited
    );

    /**
     * @brief Action for a degraded link on the main recovery ladder.
     */
    enum class DegradedAction
    {
        SoftRelock, ///< RX-only reset when the lock loss is recoverable in place.
        Recover,    ///< Full chip-side re-init.
        RecoverLink ///< Re-init plus an HPD/EDID re-negotiation.
    };

    /**
     * @brief Pure degraded-path action choice (unit-tested): SoftRelock
     *        for a lock-loss finding with TMDS present and budget left;
     *        otherwise RecoverLink or Recover.
     */
    struct DegradedDecisionInput
    {
        bool lockLossFinding = false;
        bool tmdsPresent     = false;
        int  softRelockFails = 0;
        int  maxSoftRelocks  = 0;
        bool reNegotiating   = false;
    };

    [[nodiscard]] static DegradedAction DecideDegradedAction (const DegradedDecisionInput &in);

    /**
     * @brief Escalation-counter update: a re-init that reached LVDS lock
     *        resets the failed-recovery ladder, one that did not advances it
     *        (a silent re-init must not stall escalation forever).
     * @return 0 on a locked re-init, else recoverFails + 1.
     */
    static int RecoverFailsAfterReinit (bool locked, int recoverFails);

    /**
     * @brief How the per-chip stall counters change this poll.
     */
    enum class StallCountUpdate
    {
        Increment, ///< Stalled and no recovery in flight: count the poll.
        Freeze,    ///< Stalled while our own recovery is in flight: leave
                   ///< the counters (and the escalation level) untouched.
        Reset      ///< Not stalled: clear the stall state.
    };

    /**
     * @brief Pure stall-counter update (unit-tested): Freeze while a
     *        recovery verdict is pending, Reset when not stalled.
     */
    static StallCountUpdate DecideStallCountUpdate (bool stalled, bool awaitingHeal);

    /**
     * @brief Action for a sticky-loss-latch edge.
     */
    enum class LossEdgeAction
    {
        None, ///< No fresh edge, the link is not locked, or the shared rate
              ///< limits forbid it.
        Heal  ///< Fresh edge on a locked link: run a clean source re-lock.
    };

    /**
     * @brief Pure loss-latch edge decision (unit-tested).
     *
     * Sticky loss latches (0x60:0x40/0x42/0x44) clear on re-init, so a 0->1
     * edge means the chip went through a loss/re-lock cycle and may be
     * "locked but dead" (all locks up, black panel, clean invariants —
     * field-verified 2026-12-22). Such an edge gets a clean source re-lock
     * (HDMI cut + restore + full re-init), not a chip-side soft re-init.
     *
     * @param latchSet    A loss/AFIFO latch bit is set.
     * @param seen        The latch was already set on the previous poll.
     * @param rateLimited Shared rate limits forbid an action.
     * @param linkLocked  RX and LVDS lock are both up.
     * @return Heal for a fresh, un-rate-limited edge on a locked link.
     */
    static LossEdgeAction DecideLossEdgeAction (bool latchSet, bool seen, bool rateLimited, bool linkLocked);

private:
    static constexpr int ReNegotiateAfter       = 5;    ///< Failed recoveries in a row before an HPD/EDID re-negotiation.
    static constexpr int PersistCycles          = 10;   ///< Degraded 500 ms polls after a recovery before it counts as failed.
    static constexpr int MinRecoverGapSec       = 5;    ///< Minimum seconds between recovery attempts on one device (reset-storm backoff).
    static constexpr int UnreachableResetCycles = 10;   ///< All-NACK polls in a row (5 s) before a reset and re-init of a hung chip.
    static constexpr int HardResetAfter         = 3;    ///< Failed HPD/EDID re-negotiations in a row before a GPIO hard reset.
    static constexpr int HardResetGapSec        = 30;   ///< Minimum seconds between hard resets on one device.
    static constexpr int ChronicCap             = 20;   ///< Degraded 500 ms polls with the link still locked before auto-recovery stops and leaves the link running.
    static constexpr int ChronicHardResetCycles = 100;  ///< Extra degraded 500 ms polls after ChronicCap before a shared GPIO hard reset (about 60 s from first degradation).
    static constexpr int SoftRelockTimeoutMs    = 2000; ///< Wait for the RX lock after a soft (RX-only) reset.
    static constexpr int MaxSoftRelocks         = 2;    ///< Failed soft re-locks in a row before escalating to a full re-init.
    static constexpr int LvdsStallCycles        = 30;   ///< Consecutive stalled polls (15 s) before the first stall action; the LVDS lock bit is field-unreliable.
    static constexpr int LvdsStallGiveUp        = 3;    ///< Hard resets spent in one stall episode before giving up on the chip.

    /**
     * @brief Evaluates the snapshot with the device's HealthMonitor; a
     *        stale snapshot reuses the previous finding and freezes debounce.
     * @return Highest-severity finding >= Degraded (empty if healthy).
     */
    Finding DegradationFinding (size_t i, const HealthSnapshot &snap, bool fresh);

    /**
     * @brief Re-seeds the monitor from a fresh verified snapshot, then
     *        verifies read-back invariants and the EDID shadow (2-of-3).
     *        A corrupt readback skips verification; a confirmed mismatch
     *        re-writes EDID once (C50 catches persistent drift later).
     */
    void VerifyAfterReinit (size_t i);

    /**
     * @brief Pulses the shared reset GPIO and re-inits every device with the
     *        one-shot Init sequence, per chip in device order. Failures are
     *        logged and counted per device; the backoff is refreshed for
     *        every chip.
     */
    void PulseResetAndReinitAll ();

    /**
     * @brief Clean re-init with source re-lock: blank/unblank the HDMI
     *        framebuffer (both panels blank briefly), pulse reset and
     *        re-init all chips, then clear every chip's latches once more
     *        (the per-chip HPD cycle can re-arm a neighbor's latches).
     */
    void CleanSourceRelock ();

    /**
     * @brief Opens I2C devices, skipping unavailable ones (all in Probe
     *        mode); @p openedPaths receives the paths aligned with devices.
     * @throws std::runtime_error if no device can be opened.
     */
    static std::vector<LontiumDevice> OpenDevices (const std::vector<std::string> &devices, const LontiumConfig &lontiumConfig, std::vector<std::string> &openedPaths);

    /// Per-chip state tokens derived from the current device state (for
    /// heartbeat refreshes outside the main poll loop).
    [[nodiscard]] std::vector<std::string> CurrentHeartbeatStates () const;

    /**
     * @brief Rewrites the heartbeat file: `<epoch> ok|degraded|unreachable
     *        ...` (one token per device). A write failure is logged once per
     *        transition.
     */
    void WriteHeartbeat (const std::vector<std::string> &states);

    /**
     * @brief Signal handler: flags the stop request.
     */
    static void HandleStopSignal (int signum);

    /**
     * @brief Installs the SIGINT/SIGTERM stop handlers.
     */
    static void InstallStopHandler ();

    /**
     * @brief Restores the default SIGINT/SIGTERM handlers.
     */
    static void RemoveStopHandler ();

    /// Device-level recovery action executed by ExecuteAttempt().
    enum class AttemptAction
    {
        Recover,          ///< Recover(false): chip-side re-init.
        RecoverForced,    ///< Recover(true): source appeared, forced TX rebuild.
        RecoverLink,      ///< RecoverLink(_edid): HPD/EDID re-negotiation.
        SoftRelock,       ///< SoftRelock(SoftRelockTimeoutMs): RX-only re-lock.
        CleanSourceRelock,///< CleanSourceRelock(): HDMI cut + re-init all.
        HardReset         ///< PulseResetAndReinitAll(): shared reset pin.
    };

    /// Result of ExecuteAttempt(): the device call only, not bookkeeping.
    struct AttemptResult
    {
        bool        ok     = false; ///< No exception was thrown.
        bool        locked = false; ///< Device verdict (for HardReset/CleanSourceRelock: true).
        std::string error;          ///< Exception text when ok is false.
    };

    /**
     * @brief Runs one recovery action, logging/absorbing its exception.
     *        Does not touch counters: each path has its own failure rules.
     */
    [[nodiscard]] AttemptResult ExecuteAttempt (size_t i, AttemptAction action, const std::string &errorPrefix);

    /// Clears the per-poll stall counters (cycles, escalation, hard resets).
    void ClearStallCounters (size_t i);

    /// Refreshes one chip's health snapshot (full or tiered) and its lastValid.
    [[nodiscard]] HealthSnapshot RefreshSnapshot (size_t i, bool &fastOrFull);

    /// Handles an all-NACK unreachable chip. Returns true when the poll is handled.
    bool HandleUnreachable (size_t i, const HealthSnapshot &snap, bool fastOrFull, std::vector<std::string> &chipStates);

    /// Handles the debounced TMDS presence edge/source-appeared path.
    bool HandleSourcePresence (size_t i, const HealthSnapshot &shown, std::vector<std::string> &chipStates);

    /// Re-applies color config when the format-change latch fires.
    void HandleFormatChange (size_t i, const HealthSnapshot &shown);

    /// Handles the stalled-output escalation ladder. Returns true when handled.
    bool HandleStall (size_t i, const HealthSnapshot &snap, const HealthSnapshot &shown, std::vector<std::string> &chipStates);

    /// Handles a fresh sticky loss-latch edge. Returns true when handled.
    bool HandleLossLatch (size_t i, const HealthSnapshot &snap, const HealthSnapshot &shown, std::vector<std::string> &chipStates);

    /// Handles the main degraded-link ladder (chronic, hard reset, retries).
    void HandleDegraded (
            size_t                       i,
            const Finding               &finding,
            const std::string           &reason,
            const HealthSnapshot        &shown,
            std::vector<std::string>    &chipStates
    );

    static std::atomic<bool> _stopRequested;       ///< Set by the signal handler.

    std::chrono::seconds _recoverWindow;           ///< Rate-limit window length.
    int                  _recoverMax;              ///< Maximum recoveries per window.
    std::vector<uint8_t> _edid;                    ///< EDID blob for the HPD/EDID re-negotiation.
    LontiumConfig        _config;                  ///< LVDS output configuration (invariants, monitors).
    std::string          _resetPin;                ///< Reset GPIO pin (same as --reset-pin), pulsed on hard resets.
    std::string          _heartbeatPath;           ///< Heartbeat file path (empty: disabled).
    bool                 _heartbeatBroken = false; ///< Heartbeat write failed (log the transition once).

    std::vector<LontiumDevice> _devices;           ///< Opened devices, in input order.
    std::vector<std::string>   _devPaths;          ///< Device paths for reporting.
    std::optional<GpioDevice>  _resetGpio;         ///< Reset GPIO, opened lazily on the first hard reset. Kept for the
                                                   ///< process lifetime so the unreachable-chip path can pulse it
                                                   ///< (I2C-only re-init cannot reach a silent chip).
    /// Per-device monitor state. Keeping the per-device fields together
    /// makes the reset transitions (healthy link, recovery, hard reset)
    /// explicit and avoids a parallel vector per flag.
    struct DeviceState
    {
        bool                                  unreachable         = false; ///< All-NACK state (reported once).
        int                                   unreachableStreak   = 0;     ///< All-NACK polls in a row.
        int                                   recoverFails        = 0;     ///< Failed recoveries in a row.
        bool                                  tmdsPresent         = false; ///< Debounced TMDS presence (source appeared).
        bool                                  tmdsSeen            = false; ///< First valid snapshot received (seeds the state).
        int                                   tmdsFlipCount       = 0;     ///< Polls in a row that disagree with tmdsPresent (absorbs one bit flip).
        int                                   persistCycles       = 0;     ///< Degraded polls since the last recovery.
        bool                                  awaitingHeal        = false; ///< A recovery ran; link recovery is not confirmed yet.
        int                                   renegFails          = 0;     ///< Failed HPD/EDID re-negotiations in a row.
        bool                                  lastAttemptWasReneg = false; ///< Last recovery attempt was a re-negotiation.
        std::chrono::steady_clock::time_point lastHardReset {};            ///< Last GPIO hard reset (backoff).
        uint32_t                              recoverWindowCount = 0;      ///< Recoveries in the current window.
        std::chrono::steady_clock::time_point recoverWindowStart {};       ///< Window start.
        std::chrono::steady_clock::time_point lastRecoverAttempt {};       ///< Last recovery attempt (backoff).
        HealthSnapshot                        lastValid;                   ///< Last valid snapshot.
        int                                   chronicStreak       = 0;     ///< Degraded polls in a row with the link still locked.
        bool                                  chronicGaveUp       = false; ///< Auto-recovery stopped for chronic degradation.
        int                                   chronicResetCount   = 0;     ///< Degraded polls since ChronicCap (hard-reset escalation).
        int                                   softRelockFails     = 0;     ///< Failed soft re-lock attempts in a row.
        int                                   lvdsStallCycles     = 0;     ///< Consecutive polls with TMDS + RX lock up and the LVDS lock down.
        int                                   lvdsStallEscalation = 0;     ///< Stall escalation level: 0-1 = Recover, 2 = RecoverLink, 3+ = HardReset.
        int                                   lvdsStallHardResets = 0;     ///< Hard resets spent in the current stall episode (give-up cap).
        bool                                  lvdsStallGaveUp     = false; ///< No further stall actions until the link locks or the source disappears.
        bool                                  lossLatchSeen       = false; ///< Loss/AFIFO latch was set on the previous poll (edge consumed unless the window was full).
        Finding                               lastFinding;                 ///< Last finding (reused on stale snapshots; debounce frozen).
        HealthSnapshot                        cache;                       ///< Cached health snapshot (tiers merged into it).
        bool                                  cacheSeeded       = false;   ///< The cache holds a valid full snapshot.
        bool                                  forceFullSnapshot = true;    ///< Next poll reads the full 65-register set (startup, recovery, format change).
        unsigned                              pollCycle         = 0;       ///< Tier counter (Fast every cycle, Medium /10, Slow /20).
    };

    std::vector<DeviceState>   _state;    ///< Per-device state in input order.
    std::vector<HealthMonitor> _monitors; ///< Per-device check engine (baseline, debounce, format change, 1-h lock-loss window).
};
