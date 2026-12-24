#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <exception>
#include <fstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "GpioDevice.h"
#include "Log.h"
#include "LontiumConfig.h"
#include "LontiumDevice.h"
#include "LontiumHealth.h"
#include "LontiumRecoverer.h"
#include "Lt8619c.h"

using namespace Lt8619c;

namespace
{

// Findings for RX-side lock or sync loss while the input TMDS clock is
// present. An RX-only reset (no HPD/EDID, no LVDS re-init) can recover
// them without blanking the panel. C10 (no TMDS clock) cannot coexist
// with tmdsClock. C16 is Warn-only and never reaches WorstDegraded. C40 is
// a sticky history latch reported while the RX lock is already OK;
// resetting the RX there would disturb a working link.
bool IsLockLossFinding (const Finding &finding)
{
    return finding.id == "C11" || finding.id == "C20" || finding.id == "C23";
}

// The RK3568 VOP feeds every converter from one HDMI source, exposed as the
// framebuffer. Blanking it (FB_BLANK_POWERDOWN = 4) silences the source and
// every chip loses lock; writing 0 restores it and the chips re-lock from
// scratch. This is the source-side lever the chip-side re-inits cannot reach:
// a "locked but dead" chip re-locks crookedly and only a clean source
// re-lock forces a good reconfiguration (field-verified).
void SetFbBlank (const int blank)
{
    if (std::ofstream out("/sys/class/graphics/fb0/blank", std::ios::trunc); out)
        out << blank;
}

} // namespace

int LontiumRecoverer::RecoverFailsAfterReinit (const bool locked, const int recoverFails)
{
    // A re-init that reached LVDS lock reset the escalation ladder; one that
    // did not (bounded wait timed out) is a failed attempt that advances it.
    return locked ? 0 : recoverFails + 1;
}

LontiumRecoverer::DegradedAction LontiumRecoverer::DecideDegradedAction (const DegradedDecisionInput &in)
{
    if (in.lockLossFinding && in.tmdsPresent && in.softRelockFails < in.maxSoftRelocks)
        return DegradedAction::SoftRelock;
    return in.reNegotiating ? DegradedAction::RecoverLink : DegradedAction::Recover;
}

LontiumRecoverer::StallAction LontiumRecoverer::DecideStallAction (const bool stalled, const int stallCycles, const int threshold, const int escalation, const bool rateLimited)
{
    if (!stalled || stallCycles < threshold || rateLimited)
        return StallAction::None;
    if (escalation <= 1)
        return StallAction::Recover;
    if (escalation == 2)
        return StallAction::RecoverLink;
    return StallAction::HardReset;
}

LontiumRecoverer::StallCountUpdate LontiumRecoverer::DecideStallCountUpdate (const bool stalled, const bool awaitingHeal)
{
    if (!stalled)
        return StallCountUpdate::Reset;
    if (awaitingHeal)
        return StallCountUpdate::Freeze;
    return StallCountUpdate::Increment;
}

LontiumRecoverer::LossEdgeAction LontiumRecoverer::DecideLossEdgeAction (const bool latchSet, const bool seen, const bool rateLimited, const bool linkLocked)
{
    if (!latchSet || seen || rateLimited || !linkLocked)
        return LossEdgeAction::None;
    return LossEdgeAction::Heal;
}

LontiumRecoverer::LontiumRecoverer (
        const std::vector<std::string> &devices,
        const LontiumConfig            &lontiumConfig,
        const std::vector<uint8_t>     &edid,
        const int                       recoverWindowSec,
        const int                       recoverMax,
        std::string                     resetPin,
        std::string                     heartbeatPath
)
        // Pre-date the timing fields so the first recoverMax recoveries fit
        // at startup.
        :
        _recoverWindow(std::chrono::seconds(recoverWindowSec)),
        _recoverMax(recoverMax),
        _edid(edid),
        _config(lontiumConfig),
        _resetPin(std::move(resetPin)),
        _heartbeatPath(std::move(heartbeatPath))
{
    _devices = OpenDevices(devices, lontiumConfig, _devPaths);
    _state.resize(_devices.size());

    // One check engine per device; the recoverer runs with debounce on.
    const auto now = std::chrono::steady_clock::now();
    _monitors.reserve(_devices.size());

    for (size_t i = 0; i < _devices.size(); ++i)
    {
        _monitors.emplace_back(lontiumConfig);
        _state[i].lastHardReset      = now - std::chrono::seconds(HardResetGapSec);
        _state[i].recoverWindowStart = now - std::chrono::seconds(recoverWindowSec);
        _state[i].lastRecoverAttempt = now - std::chrono::seconds(MinRecoverGapSec);
    }

    // Clear the sticky loss/AFIFO latches inherited from the boot init: the
    // S11 one-shot init's own HPD cycle latches a loss event on every chip,
    // and the first poll would see that stale latch as a fresh 0->1 edge and
    // fire a clean source re-lock right after boot (field incident
    // 2026-12-23: the self-trigger left the i2c-4 panel "locked but dead").
    // A NACK is not fatal: the unreachable path handles a silent chip.
    for (size_t i = 0; i < _devices.size(); ++i)
    {
        try
        {
            _devices[i].ClearEventLatches();
        }
        catch (const std::exception &) // NOLINT(bugprone-empty-catch)
        {
        }
    }
}

LontiumRecoverer::AttemptResult LontiumRecoverer::ExecuteAttempt (const size_t i, const AttemptAction action, const std::string &errorPrefix)
{
    AttemptResult result;
    try
    {
        switch (action)
        {
            case AttemptAction::Recover:
                result.locked = _devices[i].Recover();
                break;
            case AttemptAction::RecoverForced:
                result.locked = _devices[i].Recover(true);
                break;
            case AttemptAction::RecoverLink:
                result.locked = _devices[i].RecoverLink(_edid);
                break;
            case AttemptAction::SoftRelock:
                result.locked = _devices[i].SoftRelock(SoftRelockTimeoutMs);
                break;
            case AttemptAction::CleanSourceRelock:
                CleanSourceRelock();
                result.locked = true;
                break;
            case AttemptAction::HardReset:
                PulseResetAndReinitAll();
                result.locked = true;
                break;
        }
        result.ok = true;
    }
    catch (const std::exception &e)
    {
        result.error = e.what();
        SclLog(LogLevel::Error, "Lontium.Recoverer", _devPaths[i] + errorPrefix + result.error);
    }
    return result;
}

void LontiumRecoverer::ClearStallCounters (const size_t i)
{
    _state[i].lvdsStallCycles     = 0;
    _state[i].lvdsStallEscalation = 0;
    _state[i].lvdsStallHardResets = 0;
}

HealthSnapshot LontiumRecoverer::RefreshSnapshot (const size_t i, bool &fastOrFull)
{
    HealthSnapshot snap;
    fastOrFull = true;
    try
    {
        if (_state[i].forceFullSnapshot || !_state[i].cacheSeeded)
        {
            // Startup / after a recovery, format change or failed read:
            // refresh the whole 65-register cache.
            snap                = _devices[i].GetHealthSnapshot();
            _state[i].pollCycle = 0;
            fastOrFull          = true;

            if (snap.readsValid)
            {
                _state[i].cache             = snap;
                _state[i].cacheSeeded       = true;
                _state[i].forceFullSnapshot = false;
            }
        }
        else
        {
            ++_state[i].pollCycle;
            const LontiumDevice::SnapshotTier tier =
                    _state[i].pollCycle % 20 == 0   ? LontiumDevice::SnapshotTier::Slow
                    : _state[i].pollCycle % 10 == 0 ? LontiumDevice::SnapshotTier::Medium
                                                    : LontiumDevice::SnapshotTier::Fast;

            fastOrFull = tier == LontiumDevice::SnapshotTier::Fast;
            if (const HealthSnapshot part = _devices[i].GetHealthSnapshotTier(tier); part.readsValid)
            {
                // Merge the fresh tier into the cached full snapshot. Checks
                // see all 65 registers; static and config registers are at
                // most 10 s old.
                for (const auto &kv : part.regs)
                    _state[i].cache.regs[kv.first] = kv.second;

                _state[i].cache.failedReads  = 0;
                _state[i].cache.corruptReads = 0;
                _state[i].cache.totalReads   = kHealthReadsFailed;
                _state[i].cache.readsValid   = true;

                snap = _state[i].cache;
            }
            else
                snap = part;
        }
    }
    catch (const std::exception &)
    {
        snap             = {};
        snap.totalReads  = kHealthReadsFailed;
        snap.failedReads = kHealthReadsFailed;
        fastOrFull       = true;
    }

    if (snap.readsValid)
        _state[i].lastValid = snap;
    return snap;
}

bool LontiumRecoverer::HandleUnreachable (const size_t i, const HealthSnapshot &snap, const bool fastOrFull, std::vector<std::string> &chipStates)
{
    // Partial NACK: evaluate the last valid snapshot. NACKs cluster at
    // degradation moments, and the monitor's debounce stays frozen on stale
    // data. A fully silent chip must not use the stale snapshot: it looks
    // healthy and would never be touched. After 5 s of total silence, pulse
    // the reset GPIO and re-initialize all chips. A failed Medium or Slow
    // tier is one bad refresh, not proof of a silent chip (the next Fast
    // cycle decides), so only fast/full reads enter this path.
    if (!(snap.AllFailed() && fastOrFull))
        return false;

    chipStates[i] = "unreachable";
    if (!_state[i].unreachable)
        SclLog(LogLevel::Error, "Lontium.Recoverer", _devPaths[i] + " unreachable (i2c errno " + std::to_string(_devices[i].StatusBus().LastError()) + ")");

    ++_state[i].unreachableStreak;
    _state[i].unreachable   = true;
    _state[i].tmdsFlipCount = 0;
    const auto unreachableNow = std::chrono::steady_clock::now();
    if (_state[i].unreachableStreak >= UnreachableResetCycles
        && unreachableNow >= _state[i].lastRecoverAttempt + std::chrono::seconds(MinRecoverGapSec)
        && unreachableNow >= _state[i].lastHardReset + std::chrono::seconds(HardResetGapSec))
    {
        SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " unreachable x" + std::to_string(_state[i].unreachableStreak) + ": hard reset + re-init all chips");
        _state[i].lastRecoverAttempt = unreachableNow;
        _state[i].lastHardReset      = unreachableNow;
        _state[i].unreachableStreak  = 0;
        PulseResetAndReinitAll();
    }
    return true;
}

bool LontiumRecoverer::HandleSourcePresence (const size_t i, const HealthSnapshot &shown, std::vector<std::string> &chipStates)
{
    // TMDS presence (source-appeared detection) from the snapshot.
    const bool tmdsClock = (shown.Get(K80(Reg80::ClkDet)) & Bit(ClkDet::Active)) != 0;

    bool appeared = false;
    if (!_state[i].tmdsSeen)
    {
        _state[i].tmdsPresent = tmdsClock;
        _state[i].tmdsSeen    = true;
    }
    else if (tmdsClock != _state[i].tmdsPresent)
    {
        // Debounce the presence edge: a bit-flipped CLK_DET byte on a
        // loaded bus must not trigger a full reconfigure. Two consecutive
        // polls with the new state confirm the change.
        if (++_state[i].tmdsFlipCount >= 2)
        {
            _state[i].tmdsFlipCount = 0;
            _state[i].tmdsPresent   = tmdsClock;
            appeared                = tmdsClock;
        }
    }
    else
        _state[i].tmdsFlipCount = 0;

    if (!appeared)
        return false;

    SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " source appeared, reconfiguring");
    _state[i].lastRecoverAttempt = std::chrono::steady_clock::now();
    const AttemptResult result = ExecuteAttempt(i, AttemptAction::RecoverForced, " reconfigure failed: ");
    if (result.ok)
    {
        _state[i].recoverFails = RecoverFailsAfterReinit(result.locked, _state[i].recoverFails);
        if (!result.locked)
            SclLog(LogLevel::Warn, "Lontium.Recoverer", _devPaths[i] + " re-init did not reach LVDS lock (bounded wait timed out)");
        _state[i].renegFails          = 0;     // the chronic state predates the new source
        _state[i].lastAttemptWasReneg = false; // this reconfigure is a plain soft recovery
        // Re-seed the monitor from the new source; otherwise a healthy link
        // would be flagged as a mode change against the old source's values.
        VerifyAfterReinit(i);
        // The new source just got a full reconfiguration: the old source's
        // stall state is moot.
        ClearStallCounters(i);
        _state[i].lvdsStallGaveUp = false;
    }
    else
        ++_state[i].recoverFails;

    _state[i].persistCycles     = 0;
    _state[i].awaitingHeal      = true;
    _state[i].forceFullSnapshot = true;
    chipStates[i]               = "degraded"; // reconfiguration in flight
    return true;
}

void LontiumRecoverer::HandleFormatChange (const size_t i, const HealthSnapshot &shown)
{
    // A format change (H/V total shift or latched VIC change) re-applies
    // the color configuration immediately, as the vendor SDK does, before
    // the degradation is evaluated.
    if (!_monitors[i].FormatChangePending())
        return;

    _monitors[i].ConsumeFormatChange();
    SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " format change: re-applying color config");
    try
    {
        _devices[i].ColorConfig();
        // Accept the new format as the baseline, or C31/C41 would re-fire
        // every cycle on the now-accepted format (an unbounded ColorConfig
        // loop on a healthy link).
        _monitors[i].AcceptFormat(shown);
        // The CSC/YUV invariant registers just changed: refresh the full
        // cache on the next poll so C50 sees them.
        _state[i].forceFullSnapshot = true;
    }
    catch (const std::exception &e)
    {
        SclLog(LogLevel::Error, "Lontium.Recoverer", _devPaths[i] + " color config re-apply failed: " + e.what());
    }
}

bool LontiumRecoverer::HandleStall (const size_t i, const HealthSnapshot &snap, const HealthSnapshot &shown, std::vector<std::string> &chipStates)
{
    if (!snap.readsValid)
        return false;

    const bool tmdsClock  = (shown.Get(K80(Reg80::ClkDet)) & Bit(ClkDet::Active)) != 0;
    const bool rxLockUp   = (shown.Get(K80(Reg80::PllLock)) & Bit(PllLock::RxLock)) != 0;
    const bool lvdsLockUp = (shown.Get(K80(Reg80::PllLock)) & Bit(PllLock::LvdsLock)) != 0;
    const bool stalled    = tmdsClock && rxLockUp && !lvdsLockUp;

    // While our own recovery is in flight (awaitingHeal) the counters are
    // frozen, not wiped: the heal verdict of that action arrives on a poll
    // where the chip is still stalled, and wiping the escalation there would
    // reset the ladder after every failed recovery (Recover forever, never
    // reaching RecoverLink / hard reset / give-up).
    switch (DecideStallCountUpdate(stalled, _state[i].awaitingHeal))
    {
        case StallCountUpdate::Increment:
            ++_state[i].lvdsStallCycles;
            break;
        case StallCountUpdate::Freeze:
            break;
        case StallCountUpdate::Reset:
            ClearStallCounters(i);
            if (lvdsLockUp || !tmdsClock)
                _state[i].lvdsStallGaveUp = false;
            break;
    }

    const bool rateLimited = _state[i].recoverWindowCount >= static_cast<size_t>(_recoverMax)
                          || std::chrono::steady_clock::now() < _state[i].lastRecoverAttempt + std::chrono::seconds(MinRecoverGapSec)
                          || _state[i].lvdsStallGaveUp;

    const StallAction action = DecideStallAction(stalled, _state[i].lvdsStallCycles, LvdsStallCycles, _state[i].lvdsStallEscalation, rateLimited);
    if (action == StallAction::None)
        return false;

    _state[i].lvdsStallCycles    = 0;
    _state[i].lastRecoverAttempt = std::chrono::steady_clock::now();
    ++_state[i].recoverWindowCount;

    if (action == StallAction::HardReset && _state[i].lvdsStallHardResets >= LvdsStallGiveUp)
    {
        SclLog(LogLevel::Warn, "Lontium.Recoverer", _devPaths[i] + " LVDS output stalled: gave up after " + std::to_string(LvdsStallGiveUp) + " hard resets (source-side intervention needed)");
        _state[i].lvdsStallGaveUp     = true;
        _state[i].lvdsStallEscalation = 0;
        chipStates[i]                 = "degraded";
        return true;
    }

    AttemptResult result;
    switch (action)
    {
        case StallAction::Recover:
            SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " LVDS output stalled: full re-init");
            result = ExecuteAttempt(i, AttemptAction::Recover, " stall recovery failed: ");
            break;
        case StallAction::RecoverLink:
            SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " LVDS output stalled: HPD/EDID re-negotiation");
            result = ExecuteAttempt(i, AttemptAction::RecoverLink, " stall recovery failed: ");
            break;
        case StallAction::HardReset:
            SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " LVDS output stalled: hard reset + re-init of all chips");
            ++_state[i].lvdsStallHardResets;
            _state[i].lastHardReset = std::chrono::steady_clock::now();
            result = ExecuteAttempt(i, AttemptAction::HardReset, " stall recovery failed: ");
            break;
        case StallAction::None:
            break;
    }

    if (result.ok)
    {
        _state[i].lvdsStallEscalation = std::min(_state[i].lvdsStallEscalation + 1, 3);
        if (action != StallAction::HardReset)
        {
            _state[i].recoverFails = RecoverFailsAfterReinit(result.locked, _state[i].recoverFails);
            if (!result.locked)
                SclLog(LogLevel::Warn, "Lontium.Recoverer", _devPaths[i] + " stall re-init did not reach LVDS lock (bounded wait timed out)");
        }
        _state[i].softRelockFails   = 0;
        _state[i].persistCycles     = 0;
        _state[i].awaitingHeal      = true;
        _state[i].forceFullSnapshot = true;
        VerifyAfterReinit(i);
    }
    else
    {
        ++_state[i].recoverFails;
        if (action == StallAction::RecoverLink)
            ++_state[i].renegFails;
        _state[i].awaitingHeal      = false;
        _state[i].forceFullSnapshot = true;
    }

    chipStates[i] = "degraded";
    return true;
}

bool LontiumRecoverer::HandleLossLatch (const size_t i, const HealthSnapshot &snap, const HealthSnapshot &shown, std::vector<std::string> &chipStates)
{
    if (!snap.readsValid)
        return false;

    // "Locked but dead": the sticky loss latches (0x60:0x40/0x42/0x44)
    // record every lock-loss and AFIFO event, and a re-init clears them. A
    // fresh 0->1 edge means the chip went through a loss/re-lock cycle since
    // the last re-init; the re-locked output can be broken while every lock
    // bit still reads up (field-verified: black panel, all locks up, latches
    // full). A chip-side soft re-init does not heal it: the dead state can
    // read with CLEAN config invariants (field-verified 2026-12-22, 7th
    // power cycle: black panel, every invariant read back), so the edge gets
    // a clean source re-lock (HDMI cut -> restore -> full re-init of every
    // chip). C40 sees the same edge but stays Warn-only by design (it counts
    // flapping), and a Degraded finding would be swallowed by the chronic
    // branch below (the link is locked), so the edge gets its own action
    // here. The clean re-lock's final latch clear means a healthy chip never
    // pays for this again. The edge is consumed when rate-limited by the gap
    // (a recent recovery already re-inited the chip), but not when the
    // recovery window is full: that edge must survive until the window
    // expires instead of being lost forever.
    const bool lossLatch =
            (shown.Get(K60(Reg60::EventLatch0)) & Bit(EventLatch0::RxPllLoss)) != 0
            || (shown.Get(K60(Reg60::EventLatch2)) & Bit(EventLatch2::CdrLoss)) != 0
            || (shown.Get(K60(Reg60::EventLatch4)) & Bit(EventLatch4::LvdsPllLoss)) != 0
            || (shown.Get(K60(Reg60::EventLatch4)) & (Bit(EventLatch4::AfifoFull) | Bit(EventLatch4::AfifoEmpty))) != 0;

    const bool rxLockUp   = (shown.Get(K80(Reg80::PllLock)) & Bit(PllLock::RxLock)) != 0;
    const bool lvdsLockUp = (shown.Get(K80(Reg80::PllLock)) & Bit(PllLock::LvdsLock)) != 0;

    const bool windowFull  = _state[i].recoverWindowCount >= static_cast<size_t>(_recoverMax);
    const bool rateLimited = windowFull
                          || std::chrono::steady_clock::now() < _state[i].lastRecoverAttempt + std::chrono::seconds(MinRecoverGapSec)
                          || _state[i].lvdsStallGaveUp;

    const LossEdgeAction edgeAction = DecideLossEdgeAction(lossLatch, _state[i].lossLatchSeen, rateLimited, rxLockUp && lvdsLockUp);
    if (!lossLatch || !windowFull)
        _state[i].lossLatchSeen = lossLatch;

    if (edgeAction != LossEdgeAction::Heal)
        return false;

    // The clean source re-lock is the only field-verified cure for "locked
    // but dead": HDMI off -> restore -> reset pulse -> full re-init of every
    // chip.
    SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " loss latched (chip went through a lock loss): clean source re-lock (HDMI off/on + re-init all)");
    _state[i].lastRecoverAttempt = std::chrono::steady_clock::now();
    ++_state[i].recoverWindowCount;

    const AttemptResult result = ExecuteAttempt(i, AttemptAction::CleanSourceRelock, " loss-latch clean source re-lock failed: ");
    if (result.ok)
    {
        _state[i].softRelockFails   = 0;
        _state[i].persistCycles     = 0;
        _state[i].forceFullSnapshot = true;
    }
    else
    {
        ++_state[i].recoverFails;
        _state[i].awaitingHeal      = false;
        _state[i].forceFullSnapshot = true;
    }
    chipStates[i] = "degraded";
    return true;
}

void LontiumRecoverer::HandleDegraded (
        const size_t     i,
        const Finding   &finding,
        const std::string &reason,
        const HealthSnapshot &shown,
        std::vector<std::string> &chipStates)
{
    // A chronically degraded link that still transports video (RX and LVDS
    // locked) is left running. After ChronicCap degraded polls, auto-recovery
    // stops instead of escalating to periodic hard resets of both chips (the
    // reset pin is shared). A lost lock re-arms the full escalation.
    if (const bool linkUp = LinkUp(shown); linkUp)
    {
        if (++_state[i].chronicStreak >= ChronicCap)
        {
            if (!_state[i].chronicGaveUp)
            {
                _state[i].chronicGaveUp = true;
                SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " chronic degradation with the link locked: leaving it running degraded, auto-recover stopped (a persistent degradation escalates to a hard reset)");
            }
            // The capped link is left running, but not forever: a chronic
            // degradation that survives ChronicHardResetCycles more polls
            // gets the shared GPIO hard reset (30 s backoff).
            if (++_state[i].chronicResetCount >= ChronicHardResetCycles)
            {
                _state[i].chronicResetCount = 0;
                _state[i].chronicStreak     = 0;
                _state[i].chronicGaveUp     = false;
                if (std::chrono::steady_clock::now() >= _state[i].lastHardReset + std::chrono::seconds(HardResetGapSec))
                {
                    SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " chronic degradation persisted: hard reset + re-init all chips");
                    _state[i].lastHardReset = std::chrono::steady_clock::now();
                    PulseResetAndReinitAll();
                }
            }
            return;
        }
    }
    else
    {
        _state[i].chronicStreak     = 0;
        _state[i].chronicGaveUp     = false;
        _state[i].chronicResetCount = 0;
    }

    if (_state[i].awaitingHeal && ++_state[i].persistCycles >= PersistCycles)
    {
        _state[i].persistCycles = 0;
        ++_state[i].recoverFails;
        if (_state[i].lastAttemptWasReneg)
            ++_state[i].renegFails;
    }

    // Last resort for a chronically degraded chip: a full GPIO reset that
    // re-initializes every chip because the pin is shared. Not counted
    // against the recovery window; HardResetGapSec is its backoff.
    if (const auto now = std::chrono::steady_clock::now(); _state[i].renegFails >= HardResetAfter && now >= _state[i].lastHardReset + std::chrono::seconds(HardResetGapSec))
    {
        SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " chronic degradation: hard reset + re-init all chips");
        _state[i].lastHardReset = std::chrono::steady_clock::now();
        _state[i].renegFails    = 0;
        _state[i].recoverFails  = 0;
        PulseResetAndReinitAll();
        return;
    }

    if (_state[i].recoverWindowCount >= static_cast<size_t>(_recoverMax))
        return;

    // Backoff between attempts: a chip oscillating at its thermal threshold
    // would otherwise get a burst of reset pulses.
    if (const auto now = std::chrono::steady_clock::now(); now < _state[i].lastRecoverAttempt + std::chrono::seconds(MinRecoverGapSec))
        return;

    ++_state[i].recoverWindowCount;
    _state[i].lastRecoverAttempt = std::chrono::steady_clock::now();

    const bool reNegotiating      = _state[i].recoverFails >= ReNegotiateAfter;
    _state[i].lastAttemptWasReneg = reNegotiating;

    DegradedDecisionInput decision;
    decision.lockLossFinding = IsLockLossFinding(finding);
    decision.tmdsPresent     = _state[i].tmdsPresent;
    decision.softRelockFails = _state[i].softRelockFails;
    decision.maxSoftRelocks  = MaxSoftRelocks;
    decision.reNegotiating   = reNegotiating;

    if (DecideDegradedAction(decision) == DegradedAction::SoftRelock)
    {
        // Fast path for a lock loss with the input clock present: a soft RX
        // re-lock (no HPD cycle, no config rewrite) restores a good signal in
        // ~2 s without blanking the panel. Two misses escalate to the full
        // re-init below.
        SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " lock loss: soft re-lock (RX reset, no re-init)");
        const AttemptResult result = ExecuteAttempt(i, AttemptAction::SoftRelock, " recover failed: ");
        if (!result.ok)
        {
            ++_state[i].recoverFails;
            if (reNegotiating)
                ++_state[i].renegFails;
            ++_state[i].softRelockFails;
            SclLog(LogLevel::Warn, "Lontium.Recoverer", _devPaths[i] + " soft re-lock failed (" + std::to_string(_state[i].softRelockFails) + "/" + std::to_string(MaxSoftRelocks) + "), escalating to full re-init");
            _state[i].awaitingHeal      = false;
            _state[i].forceFullSnapshot = true;
            return;
        }
        if (result.locked)
        {
            SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " soft re-lock: RX lock restored");
            _state[i].softRelockFails = 0;
            _state[i].recoverFails    = 0;
            _state[i].renegFails      = 0;
            _state[i].persistCycles   = 0;
            _state[i].awaitingHeal    = false;
            // Re-seed the monitor from a fresh snapshot, or the re-lock's own
            // transient would re-trigger the checks.
            try
            {
                if (const HealthSnapshot fresh = _devices[i].GetHealthSnapshot(); fresh.readsValid)
                    _monitors[i].ResetAfterReinit(fresh);
            }
            catch (const std::exception &)
            {
            }
            _state[i].forceFullSnapshot = true;
            chipStates[i]               = "ok";
            return;
        }
        ++_state[i].softRelockFails;
        SclLog(LogLevel::Warn, "Lontium.Recoverer", _devPaths[i] + " soft re-lock failed (" + std::to_string(_state[i].softRelockFails) + "/" + std::to_string(MaxSoftRelocks) + "), escalating to full re-init");
    }

    AttemptResult result;
    if (reNegotiating)
    {
        SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " re-negotiating link (HPD/EDID)");
        result = ExecuteAttempt(i, AttemptAction::RecoverLink, " recover failed: ");
        _state[i].softRelockFails = 0;
    }
    else
    {
        SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " recovering (" + reason + ")");
        result = ExecuteAttempt(i, AttemptAction::Recover, " recover failed: ");
        _state[i].softRelockFails = 0;
    }

    if (!result.ok)
    {
        ++_state[i].recoverFails;
        if (reNegotiating)
            ++_state[i].renegFails;
        _state[i].awaitingHeal      = false;
        _state[i].softRelockFails   = 0;
        _state[i].forceFullSnapshot = true;
        return;
    }

    if (!result.locked)
        SclLog(LogLevel::Warn, "Lontium.Recoverer", _devPaths[i] + " re-init did not reach LVDS lock (bounded wait timed out)");

    // A no-lock re-init is a failed attempt: it must not reset the
    // escalation ladder, or a silent re-init would stall it forever.
    _state[i].recoverFails = RecoverFailsAfterReinit(result.locked, _state[i].recoverFails);

    _state[i].persistCycles = 0;
    _state[i].awaitingHeal  = true;
    // Re-seed the monitor from a fresh snapshot, or the recovery action's
    // own transient (locks lost, timings changing) would re-trigger the
    // checks that caused it.
    VerifyAfterReinit(i);
}

void LontiumRecoverer::Run ()
{
    InstallStopHandler();
    while (!_stopRequested)
    {
        std::vector<std::string> chipStates = CurrentHeartbeatStates();
        WriteHeartbeat(chipStates);

        for (size_t i = 0; i < _devices.size(); ++i)
        {
            // Refresh the heartbeat before any per-chip operation that may
            // block for many seconds (snapshot, recovery, reset pulse).
            WriteHeartbeat(chipStates);

            bool fastOrFull = true;
            const HealthSnapshot snap = RefreshSnapshot(i, fastOrFull);

            if (HandleUnreachable(i, snap, fastOrFull, chipStates))
                continue;
            _state[i].unreachableStreak = 0;
            _state[i].unreachable       = false;

            const HealthSnapshot shown = snap.readsValid ? snap : _state[i].lastValid;
            if (!shown.readsValid)
            {
                chipStates[i] = "degraded";
                continue;
            }

            if (HandleSourcePresence(i, shown, chipStates))
                continue;

            HandleFormatChange(i, shown);

            if (HandleStall(i, snap, shown, chipStates))
                continue;

            if (HandleLossLatch(i, snap, shown, chipStates))
                continue;

            // On a partial NACK the snapshot is the last valid one (stale):
            // the monitor's debounce is frozen and the previous reason is
            // reused. The streaks must not advance on stale data.
            const Finding     finding = DegradationFinding(i, shown, snap.readsValid);
            const std::string reason  = finding.message;
            chipStates[i]             = reason.empty() ? "ok" : "degraded";

            // The rate-limit window expires in real time for every reachable
            // chip, including healthy ones: a stalled chip has an empty reason
            // and continues below the next block, so an expiry placed after
            // that continue would be unreachable for it and a full window
            // would rate-limit it permanently.
            if (const auto now = std::chrono::steady_clock::now(); now - _state[i].recoverWindowStart > _recoverWindow)
            {
                _state[i].recoverWindowCount = 0;
                _state[i].recoverWindowStart = now;
            }

            if (reason.empty())
            {
                // Healthy link: the consecutive-failure streaks are stale
                _state[i].recoverFails      = 0;
                _state[i].renegFails        = 0;
                _state[i].persistCycles     = 0;
                _state[i].awaitingHeal      = false;
                _state[i].chronicStreak     = 0;
                _state[i].chronicGaveUp     = false;
                _state[i].chronicResetCount = 0;
                _state[i].softRelockFails   = 0;
                _state[i].tmdsFlipCount     = 0;
                continue;
            }

            HandleDegraded(i, finding, reason, shown, chipStates);
        }

        WriteHeartbeat(chipStates);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    RemoveStopHandler();

    for (size_t i = 0; i < _devices.size(); ++i)
    {
        std::string state;
        if (_state[i].unreachable)
            state = "unreachable";
        else if (_state[i].lastValid.readsValid)
        {
            const bool rxLock = (_state[i].lastValid.Get(K80(Reg80::PllLock)) & Bit(PllLock::RxLock)) != 0;
            state             = rxLock ? "locked" : "degraded";
        }
        else
            state = "no data";

        SclLog(LogLevel::Info, "Lontium.Recoverer", _devPaths[i] + " " + state + " (window " + std::to_string(_state[i].recoverWindowCount) + "/" + std::to_string(_recoverMax) + ", consecutive fails " + std::to_string(_state[i].recoverFails) + ")");
    }
}

void LontiumRecoverer::WriteHeartbeat (const std::vector<std::string> &states)
{
    if (_heartbeatPath.empty())
        return;

    std::string line = std::to_string(std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count());
    for (const auto &s : states)
    {
        line += ' ';
        line += s;
    }
    line += '\n';

    std::ofstream out(_heartbeatPath, std::ios::trunc);
    out << line;
    out.flush();
    if (out.fail())
    {
        if (!_heartbeatBroken)
        {
            _heartbeatBroken = true;
            SclLog(LogLevel::Error, "Lontium.Recoverer", "heartbeat write to " + _heartbeatPath + " failed");
        }
    }
    else
    {
        _heartbeatBroken = false;
    }
}

void LontiumRecoverer::PulseResetAndReinitAll ()
{
    WriteHeartbeat(CurrentHeartbeatStates());
    if (!_resetPin.empty())
    {
        // Open the reset GPIO only when a hard reset is actually needed:
        // exporting and configuring the pin at startup would glitch the
        // chips even though the boot init already configured them.
        if (!_resetGpio)
            _resetGpio.emplace(_resetPin, GpioDevice::Direction::OUT, GpioDevice::Value::HIGH);
        _resetGpio->PulseLow(std::chrono::milliseconds(250));
    }

    const auto now = std::chrono::steady_clock::now();

    // Per-chip full re-init in device order: the one-shot init sequence
    // (WorkInit: reset pulse, then per chip Init = RenegotiateHpd, RxReset,
    // LvdsInit, CompleteVideoPath). The previous two-phase layout (all
    // handshakes, then all video paths) left the master chip "locked but
    // dead" on the 2026-12-23 boot, while the same pulse followed by the
    // per-chip sequence restored the panel (field-verified both). A per-chip
    // failure is logged and counted and must not skip the other chips.
    for (size_t j = 0; j < _devices.size(); ++j)
    {
        // A per-chip init can take tens of seconds; keep the heartbeat
        // fresh for the external supervisor.
        WriteHeartbeat(CurrentHeartbeatStates());
        try
        {
            const bool locked = _devices[j].Init(_edid);
            _state[j].recoverFails = RecoverFailsAfterReinit(locked, _state[j].recoverFails);
            if (!locked)
                SclLog(LogLevel::Warn, "Lontium.Recoverer", _devPaths[j] + " re-init after hard reset did not reach LVDS lock (bounded wait timed out)");
            _state[j].lastAttemptWasReneg = true;
            _state[j].lastHardReset       = now;
            _state[j].lastRecoverAttempt  = now; // the pulse hit every chip: none may re-fire within the gap
            _state[j].persistCycles       = 0;
            _state[j].awaitingHeal        = true;
            // Re-seed the monitor and verify the re-init result.
            VerifyAfterReinit(j);
        }
        catch (const std::exception &e)
        {
            ++_state[j].recoverFails;
            _state[j].lastAttemptWasReneg = true;
            ++_state[j].renegFails;
            _state[j].lastHardReset       = now;
            _state[j].lastRecoverAttempt  = now;
            _state[j].cacheSeeded         = false;
            _state[j].forceFullSnapshot   = true;
            SclLog(LogLevel::Error, "Lontium.Recoverer", _devPaths[j] + " re-init after hard reset failed: " + e.what());
        }
    }
}

void LontiumRecoverer::CleanSourceRelock ()
{
    SclLog(LogLevel::Info, "Lontium.Recoverer", "clean source re-lock: cutting the HDMI, re-init of all chips, restore");
    WriteHeartbeat(CurrentHeartbeatStates());
    SetFbBlank(4); // FB_BLANK_POWERDOWN: the source goes silent, every chip loses lock
    std::this_thread::sleep_for(std::chrono::seconds(2));
    SetFbBlank(0); // FB_BLANK_UNBLANK: the source returns, the chips re-lock from scratch
    std::this_thread::sleep_for(std::chrono::seconds(2));
    PulseResetAndReinitAll();

    // Final latch clear: the per-chip HPD re-negotiation above can drop and
    // re-lock the already re-initialized neighbor, re-arming its sticky
    // loss latches after its own ClearEventLatches ran. Without this the
    // clean re-lock would immediately re-trigger the loss-latch heal.
    for (size_t j = 0; j < _devices.size(); ++j)
    {
        try
        {
            _devices[j].ClearEventLatches();
        }
        catch (const std::exception &) // NOLINT(bugprone-empty-catch)
        {
            // A NACK here is not fatal: the next poll's snapshot decides.
        }
    }
}

Finding LontiumRecoverer::DegradationFinding (const size_t i, const HealthSnapshot &snap, const bool fresh)
{
    if (!fresh)
        return _state[i].lastFinding; // stale data: debounce frozen, reuse the previous finding

    // The monitor applies the per-check debounce internally. Findings come
    // out in fixed priority order, so the first Degraded-or-worse finding is
    // the reason. Keep the vector alive: WorstDegraded returns a pointer
    // into it.
    const std::vector<Finding> findings = _monitors[i].Evaluate(snap, HealthMonitor::EvaluationScope::Resident);
    const Finding              finding  = [&] {
        if (const Finding *worst = WorstDegraded(findings))
            return *worst;
        return Finding {};
    }();
    _state[i].lastFinding = finding;
    return finding;
}

void LontiumRecoverer::VerifyAfterReinit (const size_t i)
{
    HealthSnapshot snap;
    try
    {
        snap = _devices[i].GetHealthSnapshot(true);
    }
    catch (const std::exception &)
    {
        _state[i].cacheSeeded       = false;
        _state[i].forceFullSnapshot = true;
        return; // the chip is silent; the unreachable path handles it
    }

    // Re-seed the monitor so a recovery action of our own (which loses
    // locks, changes timings, re-negotiates the format) cannot re-trigger
    // the checks that caused it.
    _monitors[i].ResetAfterReinit(snap);

    if (!snap.readsValid)
    {
        // The readback was incomplete or unstable (2-of-3 verification).
        // Verifying invariants or EDID on corrupt data would cause a false
        // re-write; C50 re-checks on later cycles.
        _state[i].cacheSeeded       = false;
        _state[i].forceFullSnapshot = true;
        if (!snap.AllFailed())
            SclLog(LogLevel::Warn, "Lontium.Recoverer", _devPaths[i] + " post-init verification skipped (" + std::to_string(snap.failedReads) + " failed, " + std::to_string(snap.corruptReads) + " corrupt reads)");
        return;
    }

    // This verified full snapshot is the freshest complete state: seed the
    // resident tier cache from it (the next poll can start at Fast).
    _state[i].cache             = snap;
    _state[i].cacheSeeded       = true;
    _state[i].forceFullSnapshot = false;
    _state[i].pollCycle         = 0;

    // Post-init verification: every config invariant must read back and
    // the EDID shadow must match the blob we just loaded.
    const std::vector<std::string> invariantFails = CheckInvariants(snap, _config);
    std::vector<uint8_t>           shadow;
    const bool                     edidOk = _devices[i].ReadEdidShadow(shadow, true) && CompareEdid(shadow, _edid) == 0;

    if (invariantFails.empty() && edidOk)
        return;

    if (!invariantFails.empty())
    {
        constexpr size_t kMaxLogged = 5;
        std::string      detail     = "post-init verification: " + std::to_string(invariantFails.size()) + " invariant mismatch";
        if (invariantFails.size() != 1)
            detail += "es";
        detail += ": ";
        for (size_t k = 0; k < std::min(invariantFails.size(), kMaxLogged); ++k)
        {
            if (k != 0)
                detail += "; ";
            detail += invariantFails[k];
        }
        if (invariantFails.size() > kMaxLogged)
            detail += "; and " + std::to_string(invariantFails.size() - kMaxLogged) + " more";
        SclLog(LogLevel::Warn, "Lontium.Recoverer", _devPaths[i] + " " + detail);
    }
    if (!edidOk)
        SclLog(LogLevel::Warn, "Lontium.Recoverer", _devPaths[i] + " post-init verification: EDID shadow mismatch, re-writing");

    // One re-write attempt, no recursion: a persistent drift is caught by
    // C50 on the later cycles.
    try
    {
        _devices[i].SetEDID(_edid);
    }
    catch (const std::exception &e)
    {
        SclLog(LogLevel::Error, "Lontium.Recoverer", _devPaths[i] + " EDID re-write failed: " + e.what());
    }
}

std::vector<LontiumDevice> LontiumRecoverer::OpenDevices (const std::vector<std::string> &devices, const LontiumConfig &lontiumConfig, std::vector<std::string> &openedPaths)
{
    std::vector<LontiumDevice> opened;
    opened.reserve(devices.size());
    openedPaths.clear();
    openedPaths.reserve(devices.size());
    for (const auto &p : devices)
        try
        {
            // Probe mode: status polling on a dedicated bus instance; the explicit 0x32 is positional.
            opened.emplace_back(p, lontiumConfig, 0x32, LontiumDevice::ProbeMode::Probe);
            openedPaths.push_back(p);
        }
        catch (const std::exception &e)
        {
            SclLog(LogLevel::Error, "Lontium.Recoverer", "device " + p + " unavailable: " + e.what());
        }

    if (opened.empty())
        throw std::runtime_error("no I2C devices available");
    return opened;
}

std::vector<std::string> LontiumRecoverer::CurrentHeartbeatStates () const
{
    std::vector<std::string> states(_devices.size(), "degraded");
    for (size_t i = 0; i < _state.size(); ++i)
    {
        if (_state[i].unreachable)
            states[i] = "unreachable";
        else if (_state[i].lastValid.readsValid)
            states[i] = LinkUp(_state[i].lastValid) ? "ok" : "degraded";
    }
    return states;
}

void LontiumRecoverer::HandleStopSignal (const int signum)
{
    (void) signum;
    _stopRequested = true;
}

void LontiumRecoverer::InstallStopHandler ()
{
    if (std::signal(SIGINT, HandleStopSignal) == SIG_ERR)
        SclLog(LogLevel::Warn, "Lontium.Recoverer", "failed to install the SIGINT handler");
    if (std::signal(SIGTERM, HandleStopSignal) == SIG_ERR)
        SclLog(LogLevel::Warn, "Lontium.Recoverer", "failed to install the SIGTERM handler");
}

void LontiumRecoverer::RemoveStopHandler ()
{
    if (std::signal(SIGINT, SIG_DFL) == SIG_ERR)
        SclLog(LogLevel::Warn, "Lontium.Recoverer", "failed to restore the SIGINT handler");
    if (std::signal(SIGTERM, SIG_DFL) == SIG_ERR)
        SclLog(LogLevel::Warn, "Lontium.Recoverer", "failed to restore the SIGTERM handler");
}

std::atomic<bool> LontiumRecoverer::_stopRequested = false;
