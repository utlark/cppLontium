#include "LontiumHealth.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <utility>

#include "Lt8619c.h"

using namespace Lt8619c;

namespace
{

// Finding output order: C01 first, then the input, PLL, video and drift
// groups.
constexpr std::array<const char *, 26> kFindingPriority = {
    "C01",
    "C04",
    "C10",
    "C11",
    "C20",
    "C21",
    "C22",
    "C23",
    "C13",
    "C17",
    "C16",
    "C30",
    "C32",
    "C31",
    "C33",
    "C40",
    "C41",
    "C50",
    "C60",
    "C61",
    "C42",
    "C12",
    "C14",
    "C15",
    "C24",
    "C34",
};

constexpr bool UniquePriority ()
{
    for (size_t i = 0; i < kFindingPriority.size(); ++i)
        for (size_t j = i + 1; j < kFindingPriority.size(); ++j)
        {
            const char *a = kFindingPriority[i];
            const char *b = kFindingPriority[j];
            while (*a != '\0' && *a == *b)
            {
                ++a;
                ++b;
            }
            if (*a == *b)
                return false;
        }
    return true;
}
static_assert(UniquePriority(), "kFindingPriority must not contain duplicate ids");

// Signal-present gate for the input-quality checks (C12-C17): activity on
// the input TMDS clock line.
bool signalPresent (const HealthSnapshot &snap)
{
    return (snap.Get(K80(Reg80::ClkDet)) & Bit(ClkDet::Active)) != 0;
}

// The baseline (kHz, totals, VTIME, VCO) is valid only when the RX PLL is
// locked. Right after a soft reset the frequency and frame counters read
// zero for a while, and a baseline from such a snapshot would break the
// drift checks.
bool rxLocked (const HealthSnapshot &snap)
{
    return (snap.Get(K80(Reg80::PllLock)) & Bit(PllLock::RxLock)) != 0;
}

// The recovered input clock has settled (ClkStable, 0x80:0x44.3). Frequency,
// H/V totals, VTIME and VCO must not be captured while the clock is moving.
bool clockStable (const HealthSnapshot &snap)
{
    return (snap.Get(K80(Reg80::FreqStatus)) & Bit(FreqStatus::ClkStable)) != 0;
}

// A snapshot may seed or replace the format baseline only when the input is
// present, the RX PLL is locked and the recovered clock is stable. A snapshot
// from a disconnected input, a pre-lock state or a settling clock carries zero
// or moving counters and would poison all drift checks.
bool baselineValid (const HealthSnapshot &snap)
{
    return snap.readsValid && signalPresent(snap) && rxLocked(snap) && clockStable(snap);
}

std::vector<std::string> InvariantDiffs (const HealthSnapshot &snap, const std::map<uint16_t, ExpectedReg> &expected)
{
    std::vector<std::string> diffs;
    for (const auto &kv : expected)
    {
        const ExpectedReg &exp = kv.second;
        if (exp.mask == 0)
            continue;

        if (const uint8_t got = snap.Get(kv.first); (got & exp.mask) != (exp.value & exp.mask))
        {
            char buf[80];
            std::snprintf(buf, sizeof buf, "0x%02X:%02X: expected 0x%02X, got 0x%02X", kv.first >> 8, kv.first & 0xFF, exp.value & exp.mask, got & exp.mask);
            diffs.emplace_back(buf);
        }
    }
    return diffs;
}

} // namespace

std::map<uint16_t, ExpectedReg> ExpectedInvariants (const HealthSnapshot &snap, const LontiumConfig &cfg)
{
    std::map<uint16_t, ExpectedReg> e;

    // Bank 0x60: fixed values written by init.
    const std::pair<uint16_t, uint8_t> fixed60[] = {
        { K60(Reg60::ChipIdHigh),   ChipIdHighValue },
        { K60(Reg60::ChipIdMid),    ChipIdMidValue  },
        { K60(Reg60::ChipIdLow),    ChipIdLowValue  },
        { K60(Reg60::RegClkGates),  0xE2            }, // bit7 not latched in HW: read-back is 0xE2, not 0xF2
        { K60(Reg60::TxClockGates), 0xFF            }, // 0xE6 is a transient in LvdsInit; final is 0xFF
        { K60(Reg60::RxSoftReset),  0xFF            },
        { K60(Reg60::TxSoftReset),  0xFF            },
        { K60(Reg60::PllSoftReset), 0xFF            },
        { K60(Reg60::RxClkDet),     0x10            }, // bit7 not latched in HW: read-back is 0x10, not 0x90
        { K60(Reg60::LvdsPll),      0x18            }, // 0x58 is a transient
        { K60(Reg60::LvdsPllLpf),   0xB0            },
        { K60(Reg60::LvdsPllPhase), 0x10            },
        { K60(Reg60::TtlPhy),       0x00            },
        { K60(Reg60::ChannelBiasC), 0x18            },
        { K60(Reg60::ChannelBiasD), 0x18            },
        { K60(Reg60::LaneCurrent0), 0x66            },
        { K60(Reg60::LaneCurrent1), 0x66            },
        { K60(Reg60::LaneCurrent2), 0x66            },
        { K60(Reg60::LaneCurrent3), 0x66            },
        { K60(Reg60::LaneCurrent4), 0x66            },
        { K60(Reg60::ClkLaneC0),    0x41            },
        { K60(Reg60::ClkLaneC1),    0x41            },
        { K60(Reg60::ClkLaneC2),    0x41            },
        { K60(Reg60::ClkLaneC3),    0x4C            },
        { K60(Reg60::ClkLaneC4),    0x41            },
        { K60(Reg60::ClkLaneD0),    0x41            },
        { K60(Reg60::ClkLaneD1),    0x41            },
        { K60(Reg60::ClkLaneD2),    0x41            },
        { K60(Reg60::ClkLaneD3),    0x4C            },
        { K60(Reg60::ClkLaneD4),    0x41            },
        { K60(Reg60::SysClk),       0x08            },
        { K60(Reg60::RefRes),       0x80            }, // external 2k: board-specific
    };
    for (const auto &kv : fixed60)
        e[kv.first] = { 0xFF, kv.second };

    // Config-dependent values (same computation as LontiumDevice::LvdsConfig).
    const auto lvdsOut           = static_cast<uint8_t>(static_cast<uint32_t>(cfg.lvdsMap) | static_cast<uint32_t>(cfg.lvdsOutput) | static_cast<uint32_t>(cfg.syncMode) | static_cast<uint32_t>(cfg.colorDepth) | static_cast<uint32_t>(cfg.cdPortSwap) | static_cast<uint32_t>(cfg.rbColorSwap));
    e[K60(Reg60::LvdsOutput)]    = { 0xFF, lvdsOut };
    e[K60(Reg60::Dither)]        = { 0xFF, static_cast<uint8_t>(cfg.colorDepth == ColorDepth::Bit_6 ? 0x38 : 0x00) };
    e[K60(Reg60::LvdsBus)]       = { 0xFF, static_cast<uint8_t>(cfg.channelWidth == ChannelWidth::Dual ? 0x01 : 0x00) };
    e[K60(Reg60::LvdsPllPrediv)] = { 0xFF, static_cast<uint8_t>(cfg.channelWidth == ChannelWidth::Dual ? 0x01 : 0x00) };

    // Input-color-dependent values (AVI info 0x80:0x71 from the snapshot).
    const uint8_t avi            = snap.Get(K80(Reg80::AviFormat));
    const bool    nonRgb         = (avi & static_cast<uint8_t>(AviFormat::NonRgb)) != 0;
    e[K60(Reg60::CscClockGates)] = { 0xFF, static_cast<uint8_t>(nonRgb ? 0x8C : 0x80) };
    e[K60(Reg60::YuvConvert)]    = { 0xFF, static_cast<uint8_t>((avi & static_cast<uint8_t>(AviFormat::YCbCr422)) != 0 ? 0x01 : 0x00) };
    e[K60(Reg60::YuvToRgb)]      = { 0xFF, static_cast<uint8_t>(nonRgb ? 0x40 | static_cast<uint8_t>(cfg.cpConvertMode) : 0x00) };

    // Bank 0x80.
    e[K80(Reg80::ClkStableOpt)] = { 0x30, 0x30 }; // we write |= 0x30, other bits are HW
    e[K80(Reg80::HpD)]          = { 0x08, 0x08 }; // software HPD on
    e[K80(Reg80::EdidIntf)]     = { 0xFF, 0x02 };
    // 0x80:0x8F (the EDID shadow offset) is an auto-incrementing pointer
    // changed by every SetEDID/ReadEdidShadow chunk. It is not a config
    // value.
    if (cfg.syncPolarity == SyncPolarity::Keep)
        e[K80(Reg80::PolarityAdjust)] = { 0xFF, 0x00 };
    else
        e[K80(Reg80::PolarityAdjust)] = { 0x00, 0x00 }; // Auto: value tracks the detected polarity

    return e;
}

std::vector<std::string> CheckInvariants (const HealthSnapshot &snap, const LontiumConfig &cfg)
{
    return InvariantDiffs(snap, ExpectedInvariants(snap, cfg));
}

size_t CompareEdid (const std::vector<uint8_t> &read, const std::vector<uint8_t> &expected)
{
    size_t       n   = 0;
    const size_t len = std::max(read.size(), expected.size());
    for (size_t i = 0; i < len; ++i)
    {
        const uint8_t a = i < read.size() ? read[i] : 0;
        if (const uint8_t b = i < expected.size() ? expected[i] : 0; a != b)
            ++n;
    }
    return n;
}

bool TimingPlausible (const StatusInfo &status)
{
    if (!status.readsValid)
        return false;

    // The timing counters are only meaningful once the chip reports the
    // recovered input clock is stable (ClkStable, 0x44.3). A read taken while
    // the clock is still settling is not a valid timing. The 2-of-3 read
    // cannot tell a settling counter from a stable one (two back-to-back
    // reads agree), so the chip's own stable bit is the gate.
    if (!status.clockStable)
        return false;

    // Active/total ranges: covers 640x480 up to 4K-class timings while
    // rejecting zero/bit-flipped values.
    if (status.activePixels < 320 || status.activePixels > 8192)
        return false;
    if (status.activeLines < 200 || status.activeLines > 8192)
        return false;
    if (status.totalPixels <= status.activePixels || status.totalPixels > 16384)
        return false;
    if (status.totalLines <= status.activeLines || status.totalLines > 4096)
        return false;

    // The blanking intervals must fit into the total (a small tolerance
    // covers chips whose counters round differently).
    const uint32_t hBlank = static_cast<uint32_t>(status.totalPixels) - status.activePixels;
    if (const uint32_t hUsed = static_cast<uint32_t>(status.frontPorchPixels) + status.syncPixels + status.backPorchPixels;
        status.frontPorchPixels > 4096 || status.backPorchPixels > 4096 || status.syncPixels > 4096 || hUsed > hBlank + 16)
        return false;

    const uint32_t vBlank = static_cast<uint32_t>(status.totalLines) - status.activeLines;
    if (const uint32_t vUsed = static_cast<uint32_t>(status.frontPorchLines) + status.syncLines + status.backPorchLines;
        status.frontPorchLines > 4096 || status.backPorchLines > 4096 || status.syncLines > 4096 || vUsed > vBlank + 16)
        return false;

    // 4K60 (594 MHz) is the upper end of this output's range.
    if (status.pixelClockKhz < 1000 || status.pixelClockKhz > 600000)
        return false;

    // Frames per second * 1000 (10..300 Hz).
    const uint64_t denom = static_cast<uint64_t>(status.totalPixels) * status.totalLines;
    if (const uint64_t fpsMilli = static_cast<uint64_t>(status.pixelClockKhz) * 1000000ULL / denom; fpsMilli < 10000 || fpsMilli > 300000)
        return false;

    return true;
}

bool TimingMatchesSnapshot (const StatusInfo &status, const HealthSnapshot &snap)
{
    if (!status.readsValid)
        return false;

    // Only comparable once the input clock is stable; a settling clock would
    // mismatch for the wrong reason (the live value is still moving).
    if (!status.clockStable)
        return false;

    if (!snap.Has(K60(Reg60::HTotalHi)) || !snap.Has(K60(Reg60::HTotalLo))
        || !snap.Has(K60(Reg60::VTotalHi)) || !snap.Has(K60(Reg60::VTotalLo))
        || !snap.Has(K80(Reg80::FreqStatus)) || !snap.Has(K80(Reg80::FreqKhzMid))
        || !snap.Has(K80(Reg80::FreqKhzLow)))
        return false;

    // H/V totals are stable integers and must match exactly. The pixel
    // clock register is refreshed once per frame and can differ by a small
    // fraction between two reads (rounding while the counter updates), so
    // allow max(4 kHz, 0.5%) tolerance; a bit-flipped frequency moves it much
    // further.
    const uint32_t snapKhz   = snap.FreqKhz();
    const uint32_t tolerance = std::max<uint32_t>(4, snapKhz / 200);
    const uint32_t khzDiff   = status.pixelClockKhz > snapKhz ? status.pixelClockKhz - snapKhz : snapKhz - status.pixelClockKhz;
    return status.totalPixels == snap.HTotal()
        && status.totalLines == snap.VTotal()
        && khzDiff <= tolerance;
}

std::string SnapshotConsistencyIssue (const HealthSnapshot &snap)
{
    // A wrong chip ID is C01's business; an invariant/config mismatch is
    // C50's. Only impossible combinations are checked here.
    if (!ChipIdOk(snap))
        return {};

    const bool sig = signalPresent(snap);
    const bool rx  = rxLocked(snap);
    if (!sig && !rx)
        return {};

    const uint32_t khz = snap.FreqKhz();
    if (sig && khz > 600000)
        return "pixel clock out of range (" + std::to_string(khz) + " kHz)";

    // A locked receiver with an active clock must report plausible H/V
    // totals. A zero frequency is C16's condition, a zero VTIME is C30's.
    if (rx && sig && khz != 0)
    {
        if (snap.Has(K60(Reg60::HTotalHi)) && snap.Has(K60(Reg60::HTotalLo)))
        {
            if (const uint16_t ht = snap.HTotal(); ht < 256 || ht > 16384)
                return "H total out of range (" + std::to_string(ht) + ")";
        }
        if (snap.Has(K60(Reg60::VTotalHi)) && snap.Has(K60(Reg60::VTotalLo)))
        {
            if (const uint16_t vt = snap.VTotal(); vt < 200 || vt > 4096)
                return "V total out of range (" + std::to_string(vt) + ")";
        }
    }

    return {};
}

bool SnapshotConsistent (const HealthSnapshot &snap)
{
    return SnapshotConsistencyIssue(snap).empty();
}

HealthMonitor::HealthMonitor (const LontiumConfig &config, const bool debounce, NowFn now) : _config(config), _debounce(debounce), _now(std::move(now))
{
}

void HealthMonitor::seedBaseline (const HealthSnapshot &snap)
{
    _baselineKhz   = snap.FreqKhz();
    _baselineHt    = snap.HTotal();
    _baselineVt    = snap.VTotal();
    _baselineVtime = snap.VTimeRaw();
    _baselineVco   = snap.Get(K80(Reg80::RxAfeVco)) & 0x3F;
}

std::vector<Finding> HealthMonitor::Evaluate (const HealthSnapshot &snap, const EvaluationScope scope)
{
    // The caller handles a fully unreachable device (all reads NACKed);
    // the engine evaluates only readable chips.
    if (snap.AllFailed())
        return {};

    // Partial NACK: ignore the snapshot and keep all debounce counters as
    // they are.
    if (!snap.readsValid)
        return {};

    if (!_baselineSeeded && baselineValid(snap))
    {
        seedBaseline(snap);
        _baselineSeeded = true;
    }

    const bool full = scope == EvaluationScope::Full;
    std::map<std::string, Finding> active;

    // Actionable checks: always run (Degraded/Recover findings and the
    // format-change latch in C16/C31/C41).
    checkC01(snap, active);
    checkC04(snap, active);
    checkC10(snap, active);
    checkC11(snap, active);
    checkC13(snap, active);
    checkC16(snap, active);
    checkC17(snap, active);
    checkC20(snap, active);
    checkC22(snap, active);
    checkC23(snap, active);
    checkC30(snap, active);
    checkC31(snap, active);
    checkC32(snap, active);
    checkC40(snap, active);
    checkC41(snap, active);
    checkC50(snap, active);

    // Diagnostic-only checks: Warn/Log findings that never reach the
    // recovery ladders. Full mode (--check/--dump/--test) always runs them.
    if (full)
    {
        checkC12(snap, active);
        checkC14(snap, active);
        checkC15(snap, active);
        checkC21(snap, active);
        checkC24(snap, active);
        checkC33(snap, active);
        checkC34(snap, active);
        checkC42(snap, active);
        checkC60(snap, active);
        checkC61(snap, active);
    }

    std::vector<Finding> out;
    for (const auto *id : kFindingPriority)
    {
        if (const auto it = active.find(id); it != active.end())
            out.push_back(it->second);
    }
    return out;
}

bool ChipIdOk (const HealthSnapshot &snap)
{
    return snap.Get(K60(Reg60::ChipIdHigh)) == ChipIdHighValue
        && snap.Get(K60(Reg60::ChipIdMid)) == ChipIdMidValue
        && snap.Get(K60(Reg60::ChipIdLow)) == ChipIdLowValue;
}

bool LinkUp (const HealthSnapshot &snap)
{
    // RX and LVDS must BOTH be locked: a lost RX lock with a stale LVDS bit
    // is a dead link, and counting it as "up" would freeze the escalation.
    const uint8_t lock = snap.Get(K80(Reg80::PllLock));
    return (lock & Bit(PllLock::RxLock)) != 0 && (lock & Bit(PllLock::LvdsLock)) != 0;
}

const Finding *WorstDegraded (const std::vector<Finding> &findings)
{
    const Finding *worst = nullptr;
    for (const auto &f : findings)
    {
        if (f.severity < Severity::Degraded)
            continue;
        // Keep the first finding on a severity tie (findings arrive in fixed
        // priority order), but never let a lower-severity finding hide a
        // higher one such as a C50 Recover behind a C20 Degraded.
        if (worst == nullptr || f.severity > worst->severity)
            worst = &f;
    }
    return worst;
}

bool HealthMonitor::bump (const std::string &id, int threshold)
{
    if (!_debounce)
        threshold = 1;
    return ++_streaks[id] >= threshold;
}

void HealthMonitor::resetStreak (const std::string &id)
{
    _streaks[id] = 0;
}

void HealthMonitor::resetC50Streaks ()
{
    static constexpr uint16_t kCritical[] = {
        K60(Reg60::RegClkGates),
        K60(Reg60::TxClockGates),
        K60(Reg60::LvdsPll),
        K60(Reg60::LvdsBus),
        K60(Reg60::LvdsOutput),
    };
    resetStreak("C50");
    for (const uint16_t key : kCritical)
        resetStreak("C50C:" + std::to_string(key));
}

bool HealthMonitor::Debounced (const std::string &id, const int threshold, const bool violated)
{
    if (!violated)
    {
        resetStreak(id);
        return false;
    }
    return bump(id, threshold);
}

void HealthMonitor::checkC01 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // Chip ID must stay 16 04 B0 for the life of the process; anything else
    // means the bus is answering with a different device (or garbage).
    if (Debounced("C01", 3, !ChipIdOk(snap)))
        active["C01"] = { "C01", Severity::Recover, "chip ID mismatch" };
}

void HealthMonitor::checkC04 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // Guard against NACK-free I2C corruption: a bit-flipped read can leave
    // every transfer "successful" while the values contradict each other.
    // The resident monitor requires two consecutive snapshots, so a single
    // transient flip cannot trigger recovery.
    const std::string issue = SnapshotConsistencyIssue(snap);
    if (Debounced("C04", 2, !issue.empty()))
        active["C04"] = { "C04", Severity::Degraded, "inconsistent I2C snapshot (likely corrupted read): " + issue };
}

void HealthMonitor::checkC10 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    if (Debounced("C10", 3, !signalPresent(snap)))
        active["C10"] = { "C10", Severity::Degraded, "no TMDS clock on the input" };
}

void HealthMonitor::checkC11 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    if (Debounced("C11", 3, (snap.Get(K80(Reg80::HsyncDet)) & Bit(HsyncDet::Detected)) == 0))
        active["C11"] = { "C11", Severity::Degraded, "no hsync detected on the input" };
}

void HealthMonitor::checkC12 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // Gated on signal presence: without a clock the EQ state is meaningless.
    const bool scanDone = (snap.Get(K80(Reg80::ClkDet)) & Bit(ClkDet::EqScanDone)) == Bit(ClkDet::EqScanDone);
    if (Debounced("C12", 5, signalPresent(snap) && !scanDone))
        active["C12"] = { "C12", Severity::Warn, "TMDS EQ scan never completes (marginal signal)" };
}

void HealthMonitor::checkC13 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // Gated on signal presence.
    const bool hewChg = (snap.Get(K80(Reg80::FreqStatus)) & Bit(FreqStatus::HewChg)) != 0;
    if (Debounced("C13", 10, signalPresent(snap) && hewChg))
        active["C13"] = { "C13", Severity::Degraded, "half-eye width changing too much (input eye degrading)" };
}

void HealthMonitor::checkC14 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // Gated on signal presence.
    const bool stable = (snap.Get(K80(Reg80::FreqStatus)) & Bit(FreqStatus::ClkStable)) != 0;
    if (Debounced("C14", 5, signalPresent(snap) && !stable))
        active["C14"] = { "C14", Severity::Warn, "input clock not stable" };
}

void HealthMonitor::checkC15 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // One-shot mode reports the link's current state; a sticky latch from
    // the past is not a current degradation.
    if (!_debounce)
        return;
    // Sticky latch: CDR dropped its lock at some point since the last clear.
    const bool cdrLoss = (snap.Get(K60(Reg60::EventLatch2)) & Bit(EventLatch2::CdrLoss)) != 0;
    if (Debounced("C15", 3, cdrLoss))
        active["C15"] = { "C15", Severity::Warn, "CDR lock loss latched (intermittent input)" };
}

void HealthMonitor::checkC16 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    if (!signalPresent(snap))
    {
        resetStreak("C16a");
        resetStreak("C16b");
        return;
    }

    const uint32_t khz = snap.FreqKhz();

    // (a) clock line is active, but the measured frequency reads zero.
    if (khz == 0)
    {
        resetStreak("C16b");
        if (bump("C16a", 3))
            active["C16"] = { "C16", Severity::Degraded, "input clock present, but FREQ_IN_KHZ reads zero" };
        return;
    }

    // (b) drift above 5% from the last stable value: the source changed mode
    // or is degrading. This is also a format-change candidate.
    resetStreak("C16a");
    if (_baselineKhz > 0 && khz != _baselineKhz)
    {
        if (const uint32_t delta = khz > _baselineKhz ? khz - _baselineKhz : _baselineKhz - khz; delta * 100 > _baselineKhz * 5)
        {
            if (bump("C16b", 5))
            {
                active["C16"]        = { "C16", Severity::Warn, "input kHz drifted >5% from baseline (mode change?)" };
                _formatChangePending = true;
            }
            return;
        }
    }
    resetStreak("C16b");
}

void HealthMonitor::checkC17 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // Gated on signal presence.
    const bool ecc = (snap.Get(K80(Reg80::HsyncDet)) & Bit(HsyncDet::EccLive)) != 0;
    if (Debounced("C17", 6, signalPresent(snap) && ecc))
        active["C17"] = { "C17", Severity::Degraded, "TMDS ECC errors on the input (marginal link)" };
}

void HealthMonitor::checkC20 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    if (Debounced("C20", 3, (snap.Get(K80(Reg80::PllLock)) & Bit(PllLock::RxLock)) == 0))
        active["C20"] = { "C20", Severity::Degraded, "RX PLL not locked" };
}

void HealthMonitor::checkC21 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // The LVDS lock bit is unreliable in the field: Warn only, never a
    // hard recovery trigger on its own.
    if (Debounced("C21", 3, (snap.Get(K80(Reg80::PllLock)) & Bit(PllLock::LvdsLock)) == 0))
        active["C21"] = { "C21", Severity::Warn, "LVDS PLL not locked" };
}

void HealthMonitor::checkC22 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    const uint8_t pll     = snap.Get(K80(Reg80::PllLock));
    const bool    calFail = (pll & Bit(PllLock::CalFail)) != 0 && (pll & Bit(PllLock::CalDone)) == 0;
    if (Debounced("C22", 3, calFail))
        active["C22"] = { "C22", Severity::Degraded, "VCO calibration failed (PLL at its limit)" };
}

void HealthMonitor::checkC23 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // The RX PLL locks only in a narrow VCO window. This is the main
    // signature of a "locked but corrupt" striped image.
    const bool interim = (snap.Get(K80(Reg80::PllLock))
                          & (Bit(PllLock::RxPllMinLock) | Bit(PllLock::RxPllMaxLock)))
                      != 0;
    if (Debounced("C23", 3, interim))
        active["C23"] = { "C23", Severity::Degraded, "intermittent RX PLL lock (min/max)" };
}

void HealthMonitor::checkC24 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // The baseline is seeded only from an RX-locked snapshot. Without a
    // baseline there is nothing to compare the VCO drift against.
    const uint32_t vco  = snap.Get(K80(Reg80::RxAfeVco)) & 0x3F;
    const uint32_t jump = vco > _baselineVco ? vco - _baselineVco : _baselineVco - vco;
    if (Debounced("C24", 3, _baselineSeeded && jump > 2))
        active["C24"] = { "C24", Severity::Log, "RX VCO current jumped >2 steps from baseline" };
}

void HealthMonitor::checkC30 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // Frame period is meaningful only while there is signal.
    const bool signal = signalPresent(snap)
                     && (snap.Get(K80(Reg80::HsyncDet)) & Bit(HsyncDet::Detected)) != 0;
    if (!signal)
    {
        resetStreak("C30a");
        resetStreak("C30b");
        return;
    }

    const uint32_t vtime = snap.VTimeRaw();

    // (a) RX is alive, but no frames are being measured.
    if (vtime == 0)
    {
        resetStreak("C30b");
        if (bump("C30a", 5))
            active["C30"] = { "C30", Severity::Degraded, "signal present, but VTIME reads zero (no frames)" };
        return;
    }

    // (b) frame period drifted more than 10% from the stable value.
    resetStreak("C30a");
    if (_baselineVtime > 0 && vtime != _baselineVtime)
    {
        if (const uint32_t delta = vtime > _baselineVtime ? vtime - _baselineVtime : _baselineVtime - vtime; delta * 100 > _baselineVtime * 10)
        {
            if (bump("C30b", 5))
                active["C30"] = { "C30", Severity::Warn, "frame period drifted >10% from baseline" };
            return;
        }
    }
    resetStreak("C30b");
}

void HealthMonitor::checkC31 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // Vendor format monitor: H or V total moved by more than 5 pixels from
    // the stable value, so the source changed format. H/V totals are only
    // meaningful with signal present, RX locked and the clock stable; a
    // disconnected or settling input reports zero/moving totals.
    const uint32_t ht = snap.HTotal();
    const uint32_t vt = snap.VTotal();

    const bool hMoved = _baselineHt != 0 && ht != _baselineHt && (ht > _baselineHt ? ht - _baselineHt : _baselineHt - ht) > 5;
    const bool vMoved = _baselineVt != 0 && vt != _baselineVt && (vt > _baselineVt ? vt - _baselineVt : _baselineVt - vt) > 5;
    if (Debounced("C31", 2, baselineValid(snap) && (hMoved || vMoved)))
    {
        active["C31"]        = { "C31", Severity::Warn, "input H/V total changed (format change)" };
        _formatChangePending = true;
    }
}

void HealthMonitor::checkC32 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    const bool fifoAbnormal = (snap.Get(K80(Reg80::VidPolarity))
                               & (Bit(VidPolarity::PclkFull) | Bit(VidPolarity::PclkEmpty)))
                           != 0;
    if (Debounced("C32", 10, fifoAbnormal))
        active["C32"] = { "C32", Severity::Degraded, "TMDS pixel-clock FIFO stuck full/empty (video generation drowning)" };
}

void HealthMonitor::checkC33 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    const bool afifo = (snap.Get(K60(Reg60::LvdsAfifo)) & (Bit(LvdsAfifoBits::Full) | Bit(LvdsAfifoBits::Empty))) != 0;
    if (Debounced("C33", 3, afifo))
        active["C33"] = { "C33", Severity::Warn, "LVDS TX AFIFO full/empty latched" };
}

void HealthMonitor::checkC34 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // One-shot mode: a sticky latch is history, not a current degradation.
    if (!_debounce)
        return;
    const bool syncLoss = (snap.Get(K60(Reg60::EventLatch0))
                           & (Bit(EventLatch0::HsyncDet) | Bit(EventLatch0::HdmiModeDet)))
                       != 0;
    if (Debounced("C34", 3, syncLoss))
        active["C34"] = { "C34", Severity::Warn, "sync/mode loss latched (transient)" };
}

void HealthMonitor::checkC40 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // One-shot mode: a sticky latch is history, not a current degradation.
    if (!_debounce)
        return;
    // Sticky loss latches while the current lock is OK record a loss event.
    // Track each of the three latches separately: a second latch setting
    // while the first is still set is a separate 0->1 edge. Count edges in a
    // 1-hour window; 5 or more edges per hour means the link is flapping.
    constexpr uint8_t kLossRxPll   = 0x01;
    constexpr uint8_t kLossLvdsPll = 0x02;
    constexpr uint8_t kLossCdr     = 0x04;
    const uint8_t     lossBits =
            (((snap.Get(K60(Reg60::EventLatch0)) & Bit(EventLatch0::RxPllLoss)) != 0) ? kLossRxPll : 0)
            | (((snap.Get(K60(Reg60::EventLatch4)) & Bit(EventLatch4::LvdsPllLoss)) != 0) ? kLossLvdsPll : 0)
            | (((snap.Get(K60(Reg60::EventLatch2)) & Bit(EventLatch2::CdrLoss)) != 0) ? kLossCdr : 0);

    if (lossBits == 0)
    {
        _lossLatchSeen = 0;
        return;
    }

    if (const bool lockOk = (snap.Get(K80(Reg80::PllLock)) & Bit(PllLock::RxLock)) != 0; !lockOk)
        return; // an ongoing loss is C20's condition, not a transient

    const auto newEdges = static_cast<uint8_t>(lossBits & ~_lossLatchSeen);
    _lossLatchSeen         = lossBits;
    if (newEdges != 0)
    {
        const auto now    = _now();
        const auto cutoff = now - std::chrono::hours(1);
        for (uint8_t bit = 1; bit != 0; bit = static_cast<uint8_t>(bit << 1))
        {
            if ((newEdges & bit) != 0)
                _lockLossTimes.push_back(now);
        }
        while (!_lockLossTimes.empty() && _lockLossTimes.front() < cutoff)
            _lockLossTimes.erase(_lockLossTimes.begin());
    }

    if (_lockLossTimes.size() >= 5)
        active["C40"] = { "C40", Severity::Degraded, "repeated lock-loss events (>=5/hour)" };
    else
        active["C40"] = { "C40", Severity::Warn, "lock-loss latch set while RX is locked" };
}

void HealthMonitor::checkC41 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // One-shot mode: a sticky latch is history, not a current degradation.
    if (!_debounce)
        return;
    // The latch is sticky and clears only on reinit. Report the 0->1 edge
    // once, then stay muted until the latch clears; otherwise one format
    // change would flag and re-apply the color config on every cycle.
    if (const bool vicChg = (snap.Get(K60(Reg60::EventLatch1)) & Bit(EventLatch1::VicChg)) != 0; !vicChg)
    {
        _vicLatchReported = false;
        resetStreak("C41");
        return;
    }
    if (_vicLatchReported)
        return;
    if (bump("C41", 2))
    {
        _vicLatchReported    = true;
        active["C41"]        = { "C41", Severity::Warn, "VIC change latched (source changed format)" };
        _formatChangePending = true;
    }
}

void HealthMonitor::checkC42 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    const bool valid = (snap.Get(K80(Reg80::EdidValid)) & Bit(EdidValidBits::Valid)) != 0;
    if (Debounced("C42", 3, !valid))
        active["C42"] = { "C42", Severity::Warn, "internal EDID shadow not valid" };
}

void HealthMonitor::checkC50 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // A drift in one of these registers means the output stage was
    // reconfigured externally, so escalate to recovery.
    static constexpr uint16_t kCritical[] = {
        K60(Reg60::RegClkGates),
        K60(Reg60::TxClockGates),
        K60(Reg60::LvdsPll),
        K60(Reg60::LvdsBus),
        K60(Reg60::LvdsOutput),
    };

    // The invariant table applies only to an LT8619C. A different chip ID
    // is C01's issue, and no invariant is meaningful.
    if (!ChipIdOk(snap))
    {
        resetC50Streaks();
        return;
    }

    const auto                    expected = ExpectedInvariants(snap, _config);
    const std::vector<std::string> diffs    = InvariantDiffs(snap, expected);
    if (diffs.empty())
    {
        resetC50Streaks();
        return;
    }
    // Advance the per-register critical streaks on every drifted snapshot
    // before the finding gate. A critical register must drift in two
    // consecutive snapshots to escalate, so a single-bit I2C flip that
    // moves between registers does not.
    bool criticalHit = false;
    for (const uint16_t key : kCritical)
    {
        const auto it      = expected.find(key);
        const bool drifted = it != expected.end()
                          && (snap.Get(key) & it->second.mask) != (it->second.value & it->second.mask);
        if (drifted)
        {
            if (bump("C50C:" + std::to_string(key), 2))
                criticalHit = true;
        }
        else
            resetStreak("C50C:" + std::to_string(key));
    }

    if (!bump("C50", 2))
        return;

    std::string msg;
    for (size_t i = 0; i < diffs.size(); ++i)
    {
        if (i != 0)
            msg += "; ";
        msg += diffs[i];
    }
    active["C50"] = { "C50", criticalHit ? Severity::Recover : Severity::Warn, std::move(msg) };
}

void HealthMonitor::checkC60 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    // This gate clocks the LVDS lock-detect logic (0x87:5). Without it,
    // C21 is invalid.
    if (const bool gate = (snap.Get(K60(Reg60::RegClkGates)) & Bit(RegClkGate::LvdsPllLock)) != 0; !gate)
        active["C60"] = { "C60", Severity::Warn, "LVDS PLL lock-detect clock gate is off (0x87:5 invalid)" };
}

void HealthMonitor::checkC61 (const HealthSnapshot &snap, std::map<std::string, Finding> &active)
{
    if (const bool powerDown = (snap.Get(K60(Reg60::LvdsPll)) & Bit(LvdsPll::PowerDown)) != 0; powerDown)
        active["C61"] = { "C61", Severity::Warn, "LVDS PLL is in power-down" };
}

void HealthMonitor::ResetAfterReinit (const HealthSnapshot &snap)
{
    _streaks.clear();
    _formatChangePending = false;
    // Reinit clears the chip's sticky latches through the INT_CLR
    // registers, so the next latched loss is a fresh 0->1 edge. Keep the
    // 1-hour event history: C40 uses it to count flapping across recovery
    // cycles.
    _lossLatchSeen       = false;
    _vicLatchReported    = false;

    // Re-seed the baseline only when the post-reinit snapshot shows the RX
    // lock. A snapshot taken before the PLL re-locks has zero or stale
    // kHz, VTIME and totals and would break the drift checks. A not-locked
    // or NACKed snapshot keeps the previous baseline.
    if (baselineValid(snap))
    {
        seedBaseline(snap);
        _baselineSeeded = true;
    }
}

void HealthMonitor::AcceptFormat (const HealthSnapshot &snap)
{
    if (!baselineValid(snap))
        return;

    // The new format is now the reference. kHz/totals/VTIME are the format
    // identity; the VCO baseline is left alone (a re-calibration after the
    // format change is exactly what C24 should log).
    if (snap.FreqKhz() > 0)
        _baselineKhz = snap.FreqKhz();
    _baselineHt = snap.HTotal();
    _baselineVt = snap.VTotal();
    if (const uint32_t vtime = snap.VTimeRaw(); vtime > 0)
        _baselineVtime = vtime;
    _baselineSeeded = true;
}
