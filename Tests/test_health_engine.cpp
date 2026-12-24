// Native unit tests for the LontiumHealth engine (pure logic, no I2C).
//
// Build and run on host x86 without CMake:
//   g++ -std=c++17 -I Include -I ThirdParty tests/test_health_engine.cpp
//       tests/catch_main.cpp Source/LontiumHealth.cpp -o /tmp/opencode/health_tests
//   /tmp/opencode/health_tests

#include <cstdint>
#include <utility>

#include <catch.hpp>

#include "LontiumHealth.h"

// Sets the 19-bit input frequency registers to the given kHz value.
// Changes only kHz bits 2:0 of 0x44; the status bits (HEW, stable) stay.
static void SetKhz (HealthSnapshot &s, const uint32_t khz)
{
    s.regs[K80(0x44)] = static_cast<uint8_t>((s.regs[K80(0x44)] & 0xF8) | ((khz >> 16) & 0x07));
    s.regs[K80(0x45)] = static_cast<uint8_t>((khz >> 8) & 0xFF);
    s.regs[K80(0x46)] = static_cast<uint8_t>(khz & 0xFF);
}

// Sets the 24-bit frame period (VTIME) registers to the given value.
static void SetVtime (HealthSnapshot &s, const uint32_t v)
{
    s.regs[K60(0x10)] = static_cast<uint8_t>((v >> 16) & 0xFF);
    s.regs[K60(0x11)] = static_cast<uint8_t>((v >> 8) & 0xFF);
    s.regs[K60(0x12)] = static_cast<uint8_t>(v & 0xFF);
}

// Sets the horizontal total (16-bit) and vertical total (12-bit) registers.
static void SetHt (HealthSnapshot &s, const uint16_t v)
{
    s.regs[K60(0x1E)] = static_cast<uint8_t>((v >> 8) & 0xFF);
    s.regs[K60(0x1F)] = static_cast<uint8_t>(v & 0xFF);
}

static void SetVt (HealthSnapshot &s, const uint16_t v)
{
    s.regs[K60(0x1C)] = static_cast<uint8_t>((v >> 8) & 0x0F);
    s.regs[K60(0x1D)] = static_cast<uint8_t>(v & 0xFF);
}

// A healthy 1080p60 snapshot: the full health set at the values of a
// correctly initialized chip. Chip ID valid, RX and LVDS locked, calibration
// done, TMDS clock and hsync present, 148490 kHz, clock stable, frame period
// 104261 sys_clk cycles, 2200x1125 totals, valid EDID shadow, and every
// config register at its expected invariant value (VESA/dual/8-bit/sync/keep,
// RGB input).
static HealthSnapshot HealthySnap ()
{
    HealthSnapshot                     s;
    const std::pair<uint16_t, uint8_t> regs[] = {
        // Identification
        { K60(0x00), 0x16 },
        { K60(0x01), 0x04 },
        { K60(0x02), 0xB0 },
        // Clock gates & soft resets
        { K60(0x04), 0xE2 },
        { K60(0x06), 0xFF },
        { K60(0x09), 0xFF },
        { K60(0x0D), 0xFF },
        { K60(0x0E), 0xFF },
        // Color pipeline (RGB input)
        { K60(0x07), 0x80 },
        { K60(0x52), 0x00 },
        { K60(0x53), 0x00 },
        // LVDS output
        { K60(0x58), 0x00 },
        { K60(0x59), 0x40 },
        { K60(0x5C), 0x01 },
        { K60(0x5F), 0x00 },
        // Reference & RX
        { K60(0x80), 0x08 },
        { K60(0x89), 0x80 },
        { K60(0x8B), 0x10 },
        // LVDS PLL & lanes
        { K60(0xA0), 0x18 },
        { K60(0xA1), 0xB0 },
        { K60(0xA2), 0x10 },
        { K60(0xA4), 0x01 },
        { K60(0xA8), 0x00 },
        { K60(0xB0), 0x66 },
        { K60(0xB1), 0x66 },
        { K60(0xB2), 0x66 },
        { K60(0xB3), 0x66 },
        { K60(0xB4), 0x66 },
        { K60(0xB5), 0x41 },
        { K60(0xB6), 0x41 },
        { K60(0xB7), 0x41 },
        { K60(0xB8), 0x4C },
        { K60(0xB9), 0x41 },
        { K60(0xBB), 0x41 },
        { K60(0xBC), 0x41 },
        { K60(0xBD), 0x41 },
        { K60(0xBE), 0x4C },
        { K60(0xBF), 0x41 },
        { K60(0xBA), 0x18 },
        { K60(0xC0), 0x18 },
        // HDMI RX status
        { K80(0x05), 0x00 },
        { K80(0x06), 0x08 },
        { K80(0x17), 0x00 },
        { K80(0x2C), 0x30 },
        { K80(0x43), 0x87 }, // CLK_DET + EQ scan done on all 3 channels
        { K80(0x13), 0x01 }, // HSYNC_DET
        { K80(0x44), 0x0A }, // kHz[18:16] = 2, clock stable
        { K80(0x71), 0x00 }, // AVI info: RGB
        { K80(0x87), 0x38 }, // RxLock | LvdsLock | CalDone
        { K80(0x8E), 0x02 },
        { K80(0x91), 0x01 }, // EDID shadow valid
    };
    for (const auto &kv : regs)
        s.regs[kv.first] = kv.second;
    SetKhz(s, 148490);
    SetVtime(s, 104261);
    SetHt(s, 2200);
    SetVt(s, 1125);
    s.totalReads = s.regs.size();
    s.readsValid = true;
    return s;
}

// A healthy snapshot with one extra register value applied.
static HealthSnapshot SnapWith (const uint16_t key, const uint8_t value)
{
    HealthSnapshot s = HealthySnap();
    s.regs[key]  = value;
    return s;
}

// A fresh monitor already seeded with the healthy baseline.
struct SeededMonitor : HealthMonitor
{
    SeededMonitor () : HealthMonitor(LontiumConfig())
    {
        (void) Evaluate(HealthySnap());
    }
};

// Runs @p times and returns the findings of the last run.
static std::vector<Finding> EvalN (HealthMonitor &mon, const HealthSnapshot &snap, const int times)
{
    std::vector<Finding> f;
    for (int i = 0; i < times; ++i)
        f = mon.Evaluate(snap);
    return f;
}


TEST_CASE("C01 chip ID: healthy snapshot produces no finding")
{
    LontiumConfig cfg;
    HealthMonitor mon(cfg);
    REQUIRE(mon.Evaluate(HealthySnap()).empty()); // seeds the baseline
    REQUIRE(mon.Evaluate(HealthySnap()).empty());
}

TEST_CASE("C01 chip ID: mismatch escalates to Recover after 3 consecutive")
{
    SeededMonitor mon;
    auto bad = SnapWith(K60(0x00), 0x00); // not an LT8619C
    REQUIRE(mon.Evaluate(bad).empty()); // 1st
    REQUIRE(mon.Evaluate(bad).empty()); // 2nd
    const auto f = mon.Evaluate(bad);   // 3rd
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C01");
    REQUIRE(f[0].severity == Severity::Recover);
}

TEST_CASE("C01 chip ID: debounce disabled fires immediately")
{
    LontiumConfig cfg;
    HealthMonitor mon(cfg, false);
    auto bad = SnapWith(K60(0x01), 0x99);
    const auto f        = mon.Evaluate(bad);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C01");
    REQUIRE(f[0].severity == Severity::Recover);
}

TEST_CASE("all reads failed: no findings (unreachable is the caller's call)")
{
    LontiumConfig  cfg;
    HealthMonitor  mon(cfg);
    HealthSnapshot s;
    s.totalReads  = kHealthReadsFailed;
    s.failedReads = kHealthReadsFailed;
    s.readsValid  = false;
    REQUIRE(mon.Evaluate(s).empty());
}

TEST_CASE("first snapshot seeds the baseline without findings")
{
    LontiumConfig cfg;
    HealthMonitor mon(cfg);
    REQUIRE(mon.Evaluate(HealthySnap()).empty());
}

TEST_CASE("one-shot (debounce off): first snapshot has no spurious drift findings")
{
    // --check runs a temporary monitor with debounce off on one snapshot.
    // The baseline must be seeded inside that call and must not cause drift
    // findings against itself.
    LontiumConfig cfg;
    HealthMonitor mon(cfg, false);
    REQUIRE(mon.Evaluate(HealthySnap()).empty());
}

TEST_CASE("partial NACK: no findings on missing registers, debounce frozen")
{
    SeededMonitor mon;
    auto partial = HealthySnap();
    partial.regs.erase(K80(0x44));
    partial.failedReads = 1;
    partial.readsValid  = false;
    REQUIRE(mon.Evaluate(partial).empty());
}

TEST_CASE("C10 no TMDS clock: Degraded after 3 consecutive")
{
    SeededMonitor mon;
    auto noclk = SnapWith(K80(0x43), 0x00); // CLK_DET clear
    REQUIRE(mon.Evaluate(noclk).empty());
    REQUIRE(mon.Evaluate(noclk).empty());
    const auto f = mon.Evaluate(noclk);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C10");
    REQUIRE(f[0].severity == Severity::Degraded);
}

TEST_CASE("C11 no hsync: Degraded after 3 consecutive")
{
    SeededMonitor mon;
    auto nohs = SnapWith(K80(0x13), 0x00); // hsync not detected
    const auto f         = EvalN(mon, nohs, 3);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C11");
    REQUIRE(f[0].severity == Severity::Degraded);
}

TEST_CASE("C12 EQ scan not done: Warn after 5 consecutive")
{
    SeededMonitor mon;
    auto eq = SnapWith(K80(0x43), 0x83); // CLK_DET set, scan done on 2 of 3 channels
    const auto f       = EvalN(mon, eq, 5);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C12");
    REQUIRE(f[0].severity == Severity::Warn);
}

TEST_CASE("C13 HEW changed too much: Degraded after 10 consecutive")
{
    SeededMonitor mon;
    auto hew = SnapWith(K80(0x44), 0x1A); // kHz hi = 2, HEW bits 6:4 = 001
    const auto f        = EvalN(mon, hew, 10);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C13");
    REQUIRE(f[0].severity == Severity::Degraded);
}

TEST_CASE("C14 clock not stable: Warn after 5 consecutive")
{
    SeededMonitor mon;
    auto unst = SnapWith(K80(0x44), 0x02); // kHz hi = 2, clock stable clear
    const auto f         = EvalN(mon, unst, 5);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C14");
    REQUIRE(f[0].severity == Severity::Warn);
}

TEST_CASE("C15 CDR loss latch: Warn after 3 consecutive (and C40 sees the same edge)")
{
    SeededMonitor mon;
    auto cdr = SnapWith(K60(0x42), 0x40); // CDR loss latched
    const auto f        = EvalN(mon, cdr, 3);
    // The CDR loss latch is both a C15 condition and a C40 transient-loss
    // event (the catalog maps C40 to 0x60:0x42 bit6), so both findings are
    // expected.
    REQUIRE(f.size() == 2);
    REQUIRE(f[0].id == "C40");
    REQUIRE(f[1].id == "C15");
    REQUIRE(f[1].severity == Severity::Warn);
}

TEST_CASE("C16 zero kHz with clock present: Degraded after 3")
{
    SeededMonitor mon;
    auto zero = HealthySnap();
    SetKhz(zero, 0);
    zero.regs[K80(0x44)] = 0x08; // clock stable, but kHz all zero
    const auto f         = EvalN(mon, zero, 3);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C16");
    REQUIRE(f[0].severity == Severity::Degraded);
}

TEST_CASE("C16 kHz drift >5%: Warn after 5 + format change pending")
{
    SeededMonitor mon;
    auto near = HealthySnap();
    SetKhz(near, 150000);               // about 1.0%, below the 5% threshold
    REQUIRE(mon.Evaluate(near).empty());
    auto drift = HealthySnap();
    SetKhz(drift, 156000); // about 5.06%, above the threshold
    for (int i = 0; i < 4; ++i)
        REQUIRE(mon.Evaluate(drift).empty());
    const auto f = mon.Evaluate(drift);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C16");
    REQUIRE(f[0].severity == Severity::Warn);
    REQUIRE(mon.FormatChangePending());
}

TEST_CASE("C17 live ECC errors: Degraded after 6 consecutive")
{
    SeededMonitor mon;
    auto ecc = SnapWith(K80(0x13), 0x09); // hsync detected + ECC error live
    const auto f        = EvalN(mon, ecc, 6);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C17");
    REQUIRE(f[0].severity == Severity::Degraded);
}

TEST_CASE("C20 RX PLL lock lost: Degraded after 3")
{
    SeededMonitor mon;
    auto nolock = SnapWith(K80(0x87), 0x28); // LvdsLock | CalDone, RxLock clear
    const auto f           = EvalN(mon, nolock, 3);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C20");
    REQUIRE(f[0].severity == Severity::Degraded);
}

TEST_CASE("C21 LVDS PLL lock lost: Warn only (bit is unreliable, F4)")
{
    SeededMonitor mon;
    auto nolock = SnapWith(K80(0x87), 0x18); // RxLock | CalDone, LvdsLock clear
    const auto f           = EvalN(mon, nolock, 3);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C21");
    REQUIRE(f[0].severity == Severity::Warn);
}

TEST_CASE("C22 calibration failed: Degraded after 3")
{
    SeededMonitor mon;
    auto calfail = SnapWith(K80(0x87), 0x34); // RxLock | LvdsLock | CalFail, CalDone clear
    const auto f            = EvalN(mon, calfail, 3);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C22");
    REQUIRE(f[0].severity == Severity::Degraded);
}

TEST_CASE("C23 intermittent RX PLL lock (min/max): Degraded after 3")
{
    SeededMonitor mon;
    auto interim = SnapWith(K80(0x87), 0x39); // 0x38 | RxPllMinLock
    const auto f            = EvalN(mon, interim, 3);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C23");
    REQUIRE(f[0].severity == Severity::Degraded);
    REQUIRE(f[0].message == "intermittent RX PLL lock (min/max)");
}

TEST_CASE("C24 VCO current jumped >2 steps: Log after 3")
{
    SeededMonitor mon;
    auto vco = SnapWith(K80(0x7F), 0x05); // 5 steps away
    const auto f        = EvalN(mon, vco, 3);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C24");
    REQUIRE(f[0].severity == Severity::Log);
}

TEST_CASE("C30 zero VTIME with signal: Degraded after 5")
{
    SeededMonitor mon;
    auto noframe = HealthySnap();
    SetVtime(noframe, 0);
    const auto f = EvalN(mon, noframe, 5);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C30");
    REQUIRE(f[0].severity == Severity::Degraded);
}

TEST_CASE("C30 VTIME drift >10%: Warn after 5")
{
    SeededMonitor mon;
    auto drift = HealthySnap();
    SetVtime(drift, 115000);            // ~10.3% above baseline
    const auto f = EvalN(mon, drift, 5);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C30");
    REQUIRE(f[0].severity == Severity::Warn);
}

TEST_CASE("C31 format change: H total Δ>5 for 2 cycles → Warn + pending")
{
    SeededMonitor mon;
    auto fmt = HealthySnap();
    SetHt(fmt, 2250);                   // Δ = 50
    REQUIRE(mon.Evaluate(fmt).empty()); // 1st cycle
    const auto f = mon.Evaluate(fmt);   // 2nd cycle
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C31");
    REQUIRE(f[0].severity == Severity::Warn);
    REQUIRE(mon.FormatChangePending());
    mon.ConsumeFormatChange();
    REQUIRE_FALSE(mon.FormatChangePending());
}

TEST_CASE("C31 small drift (Δ=3): no format change")
{
    SeededMonitor mon;
    auto fmt = HealthySnap();
    SetHt(fmt, 2203);
    for (int i = 0; i < 3; ++i)
        REQUIRE(mon.Evaluate(fmt).empty());
    REQUIRE_FALSE(mon.FormatChangePending());
}

TEST_CASE("C31: gated by signal, RX lock and clock stable")
{
    SeededMonitor mon;

    auto nodead_ht = HealthySnap();
    SetHt(nodead_ht, 2250);

    // No signal: H/V totals are not meaningful and must not cause a format change.
    auto nosig            = nodead_ht;
    nosig.regs[K80(0x43)] = 0x00;
    for (int i = 0; i < 3; ++i)
    {
        const auto f = mon.Evaluate(nosig);
        REQUIRE(std::none_of(f.begin(), f.end(), [] (const Finding &x) { return x.id == "C31"; }));
    }
    REQUIRE_FALSE(mon.FormatChangePending());

    // RX not locked: same.
    auto nolock            = nodead_ht;
    nolock.regs[K80(0x87)] = 0x28;
    for (int i = 0; i < 3; ++i)
    {
        const auto f = mon.Evaluate(nolock);
        REQUIRE(std::none_of(f.begin(), f.end(), [] (const Finding &x) { return x.id == "C31"; }));
    }
    REQUIRE_FALSE(mon.FormatChangePending());

    // Clock not stable: still settling.
    auto unstable            = nodead_ht;
    unstable.regs[K80(0x44)] = 0x02;
    for (int i = 0; i < 3; ++i)
    {
        const auto f = mon.Evaluate(unstable);
        REQUIRE(std::none_of(f.begin(), f.end(), [] (const Finding &x) { return x.id == "C31"; }));
    }
    REQUIRE_FALSE(mon.FormatChangePending());
}

TEST_CASE("C32 TMDS FIFO full: Degraded after 10")
{
    SeededMonitor mon;
    auto fifo = SnapWith(K80(0x17), 0x20); // TMDS pclk FIFO full (bit5)
    const auto f         = EvalN(mon, fifo, 10);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C32");
    REQUIRE(f[0].severity == Severity::Degraded);
}

TEST_CASE("C33 LVDS AFIFO latch: Warn after 3")
{
    SeededMonitor mon;
    auto afifo = SnapWith(K60(0x58), 0x01); // AFIFO full latched
    const auto f          = EvalN(mon, afifo, 3);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C33");
    REQUIRE(f[0].severity == Severity::Warn);
}

TEST_CASE("C34 sync/mode loss latch: Warn after 3")
{
    SeededMonitor mon;
    auto sync = SnapWith(K60(0x40), 0x08); // HSYNC_DET event latched
    const auto f         = EvalN(mon, sync, 3);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C34");
    REQUIRE(f[0].severity == Severity::Warn);
}

TEST_CASE("C40 transient lock loss with lock OK: Warn")
{
    SeededMonitor mon;
    auto loss = SnapWith(K60(0x40), 0x40); // RxPllLoss latched, current RxLock OK
    const auto f         = mon.Evaluate(loss);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C40");
    REQUIRE(f[0].severity == Severity::Warn);
}

TEST_CASE("C40 five lock losses within an hour: Degraded")
{
    LontiumConfig cfg;
    auto          t = std::chrono::steady_clock::now();
    HealthMonitor mon(cfg, true, [&] { return t; });
    (void) mon.Evaluate(HealthySnap()); // seed

    for (int i = 0; i < 4; ++i)
    {
        auto loss = SnapWith(K60(0x40), 0x40); // RxPllLoss latched
        const auto f         = mon.Evaluate(loss);
        REQUIRE(f.size() == 1);
        REQUIRE(f[0].id == "C40");
        REQUIRE(f[0].severity == Severity::Warn);
        // Reinit clears the latches and the edge state.
        auto healed = SnapWith(K60(0x40), 0x00);
        mon.ResetAfterReinit(healed);
        t += std::chrono::seconds(60);
    }

    auto loss = SnapWith(K60(0x40), 0x40); // 5th loss inside the hour
    const auto f         = mon.Evaluate(loss);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C40");
    REQUIRE(f[0].severity == Severity::Degraded);
}

TEST_CASE("C40 counts per-latch edges even while another latch stays set")
{
    LontiumConfig cfg;
    auto          t = std::chrono::steady_clock::now();
    HealthMonitor mon(cfg, true, [&] { return t; });
    (void) mon.Evaluate(HealthySnap()); // seed

    auto rxOnly = SnapWith(K60(0x40), 0x40); // RxPllLoss latched (stays set)
    auto rxCdr = SnapWith(K60(0x40), 0x40);
    rxCdr.regs[K60(0x42)]  = 0x40; // CDR loss toggles: each 0->1 is an edge

    auto c40Severity = [&] (const HealthSnapshot &s) {
        const auto f = mon.Evaluate(s);
        for (const auto &x : f)
            if (x.id == "C40")
                return x.severity;
        return Severity::Log;
    };

    REQUIRE(c40Severity(rxOnly) == Severity::Warn); // edge 1
    t += std::chrono::seconds(60);
    REQUIRE(c40Severity(rxCdr) == Severity::Warn);  // edge 2 (second bit)
    for (int i = 0; i < 3; ++i)
    {
        t += std::chrono::seconds(60);
        REQUIRE(c40Severity(rxOnly) == Severity::Warn);                                // clears the CDR seen bit
        t += std::chrono::seconds(60);
        REQUIRE(c40Severity(rxCdr) == (i == 2 ? Severity::Degraded : Severity::Warn)); // edges 3,4,5
    }
}

TEST_CASE("WorstDegraded: selects maximum severity, not just first")
{
    const std::vector<Finding> findings = {
        { "C20", Severity::Degraded, "no RX lock"     },
        { "C50", Severity::Recover,  "critical drift" },
        { "C31", Severity::Warn,     "format"         },
    };
    const Finding *worst = WorstDegraded(findings);
    REQUIRE(worst != nullptr);
    REQUIRE(worst->id == "C50");

    const std::vector<Finding> tie = {
        { "C20", Severity::Degraded, "first"  },
        { "C04", Severity::Degraded, "second" },
    };
    REQUIRE(WorstDegraded(tie)->id == "C20");
}

TEST_CASE("C41 VIC change latch: Warn after 2 + format change pending")
{
    SeededMonitor mon;
    auto vic = SnapWith(K60(0x41), 0x80); // VIC change latched
    REQUIRE(mon.Evaluate(vic).empty()); // 1st
    const auto f = mon.Evaluate(vic);   // 2nd
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C41");
    REQUIRE(f[0].severity == Severity::Warn);
    REQUIRE(mon.FormatChangePending());
}

TEST_CASE("C42 EDID shadow invalid: Warn after 3")
{
    SeededMonitor mon;
    auto edid = SnapWith(K80(0x91), 0x00); // valid clear
    const auto f         = EvalN(mon, edid, 3);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C42");
    REQUIRE(f[0].severity == Severity::Warn);
}

TEST_CASE("ExpectedInvariants: default config (dual/8-bit/vesa/sync/keep, RGB input)")
{
    LontiumConfig cfg;
    const auto    e = ExpectedInvariants(HealthySnap(), cfg);
    REQUIRE(e.at(K60(0x5C)).value == 0x01);                 // dual
    REQUIRE(e.at(K60(0xA4)).value == 0x01);                 // dual
    REQUIRE(e.at(K60(0x59)).value == 0x40);                 // vesa, out on, sync, 8-bit
    REQUIRE(e.at(K60(0x5F)).value == 0x00);                 // 8-bit: no dither
    REQUIRE(e.at(K60(0x07)).value == 0x80);                 // RGB: CSC pipeline gated
    REQUIRE(e.at(K60(0x53)).value == 0x00);                 // RGB: no YCbCr->RGB
    REQUIRE(e.at(K60(0x8B)).value == 0x10);                 // bit7 not latched in HW
    REQUIRE_FALSE(e.count(K80(0x8F)));                      // EDID offset pointer: not an invariant
    REQUIRE(e.at(K80(0x05)) == ExpectedReg { 0xFF, 0x00 }); // Keep: full check
}

TEST_CASE("ExpectedInvariants: single link")
{
    LontiumConfig cfg;
    cfg.channelWidth = ChannelWidth::Single;
    const auto e     = ExpectedInvariants(HealthySnap(), cfg);
    REQUIRE(e.at(K60(0x5C)).value == 0x00);
    REQUIRE(e.at(K60(0xA4)).value == 0x00);
}

TEST_CASE("ExpectedInvariants: 4:2:2 source with hdtv convert mode")
{
    LontiumConfig cfg;                      // cpConvertMode defaults to HDTV (0x20)
    auto snap = SnapWith(K80(0x71), 0x21); // AVI info: YCbCr 4:2:2
    const auto e         = ExpectedInvariants(snap, cfg);
    REQUIRE(e.at(K60(0x07)).value == 0x8C); // CSC pipeline ungated
    REQUIRE(e.at(K60(0x52)).value == 0x01); // 422 -> 444
    REQUIRE(e.at(K60(0x53)).value == 0x60); // 0x40 | HDTV(0x20)
}

TEST_CASE("CheckInvariants: a flipped register produces one line")
{
    LontiumConfig cfg;
    auto snap = SnapWith(K60(0xA0), 0x10); // expected 0x18
    const auto diffs     = CheckInvariants(snap, cfg);
    REQUIRE(diffs.size() == 1);
    REQUIRE(diffs[0].find("0x60:A0") != std::string::npos);
}

TEST_CASE("CheckInvariants: masked registers only compare the masked bits")
{
    LontiumConfig cfg;
    auto ok = SnapWith(K80(0x2C), 0x38); // bits5:4 = 0b11 as expected, bits7:6 junk
    REQUIRE(CheckInvariants(ok, cfg).empty());
    auto bad = SnapWith(K80(0x2C), 0x18); // bits5:4 = 0b01
    const auto diffs    = CheckInvariants(bad, cfg);
    REQUIRE(diffs.size() == 1);
    REQUIRE(diffs[0].find("0x80:2C") != std::string::npos);
}

TEST_CASE("C50 critical drift (LVDS PLL reg): Recover after 2")
{
    SeededMonitor mon;
    auto drift = SnapWith(K60(0xA0), 0x10); // A0 is in the critical set
    REQUIRE(mon.Evaluate(drift).empty()); // 1st
    const auto f = mon.Evaluate(drift);   // 2nd
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C50");
    REQUIRE(f[0].severity == Severity::Recover);
}

TEST_CASE("C50 non-critical drift (lane clock setup): Warn after 2")
{
    SeededMonitor mon;
    auto drift = SnapWith(K60(0xB8), 0x41); // expected 0x4C, not critical
    const auto f          = EvalN(mon, drift, 2);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C50");
    REQUIRE(f[0].severity == Severity::Warn);
}

TEST_CASE("C60 lock-detect clock gate off: Warn")
{
    SeededMonitor mon;
    auto off = SnapWith(K60(0x04), 0xE0); // bit1 (LvdsPllLock gate) clear
    const auto f        = mon.Evaluate(off); // C60 fires immediately; C50 still debouncing
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C60");
    REQUIRE(f[0].severity == Severity::Warn);
}

TEST_CASE("C61 LVDS PLL in power-down: Warn")
{
    SeededMonitor mon;
    auto pd = SnapWith(K60(0xA0), 0x98); // 0x18 | PowerDown
    const auto f       = mon.Evaluate(pd); // C61 fires immediately; C50 still debouncing
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C61");
    REQUIRE(f[0].severity == Severity::Warn);
}

TEST_CASE("CompareEdid: counts differing bytes")
{
    REQUIRE(CompareEdid({ 0x00, 0x01, 0x02 }, { 0x00, 0x01, 0x02 }) == 0);
    REQUIRE(CompareEdid({ 0x00, 0x01, 0x02 }, { 0x00, 0x01, 0x99 }) == 1);
    REQUIRE(CompareEdid({ 0x00, 0x01 }, { 0x00, 0x01, 0x02 }) == 1); // length mismatch counts
}

// A plausible 1080p60 timing that matches HealthySnap(): 2200x1125 at 148490 kHz.
static StatusInfo GoodStatus ()
{
    StatusInfo s;
    s.activePixels     = 1920;
    s.activeLines      = 1080;
    s.totalPixels      = 2200;
    s.totalLines       = 1125;
    s.frontPorchPixels = 88;
    s.syncPixels       = 44;
    s.backPorchPixels  = 148;
    s.frontPorchLines  = 4;
    s.syncLines        = 5;
    s.backPorchLines   = 36;
    s.pixelClockKhz    = 148490;
    s.tmdsClock        = true;
    s.hsyncDetected    = true;
    s.clockStable      = true;
    s.rxLock           = true;
    s.lvdsLock         = true;
    s.readsValid       = true;
    return s;
}

TEST_CASE("TimingPlausible: a real 1080p timing passes")
{
    REQUIRE(TimingPlausible(GoodStatus()));
}

TEST_CASE("Timing: a read on an unstable clock is not a valid timing")
{
    // The clock is still settling: the counters are moving, so neither the
    // plausibility check nor the snapshot cross-check may accept them.
    auto s        = GoodStatus();
    s.clockStable = false;
    REQUIRE_FALSE(TimingPlausible(s));

    auto s2                   = GoodStatus();
    s2.clockStable            = false;
    const HealthSnapshot snap = HealthySnap();
    REQUIRE_FALSE(TimingMatchesSnapshot(s2, snap));
}

TEST_CASE("TimingPlausible and snapshot consistency accept 4K timings")
{
    StatusInfo s;
    s.activePixels     = 3840;
    s.activeLines      = 2160;
    s.totalPixels      = 4400;
    s.totalLines       = 2250;
    s.frontPorchPixels = 176;
    s.syncPixels       = 88;
    s.backPorchPixels  = 296;
    s.frontPorchLines  = 8;
    s.syncLines        = 10;
    s.backPorchLines   = 72;
    s.pixelClockKhz    = 594000; // 4K60 TMDS clock
    s.tmdsClock        = true;
    s.hsyncDetected    = true;
    s.clockStable      = true;
    s.rxLock           = true;
    s.lvdsLock         = true;
    s.readsValid       = true;
    REQUIRE(TimingPlausible(s));

    // The snapshot frequency field is 19-bit (max 524287 kHz), so the
    // snapshot cross-check is exercised with 4K30 (297 MHz).
    s.pixelClockKhz = 297000;
    auto snap       = HealthySnap();
    SetKhz(snap, 297000);
    SetHt(snap, 4400);
    SetVt(snap, 2250);
    REQUIRE(SnapshotConsistencyIssue(snap).empty());
    REQUIRE(TimingMatchesSnapshot(s, snap));
}

TEST_CASE("TimingPlausible: corrupt status reads are rejected")
{
    auto s       = GoodStatus();
    s.readsValid = false;
    REQUIRE_FALSE(TimingPlausible(s));

    // Zero/huge active values (bit-flipped read, never reported as 0x0).
    s              = GoodStatus();
    s.activePixels = 0;
    REQUIRE_FALSE(TimingPlausible(s));

    s             = GoodStatus();
    s.activeLines = 0;
    REQUIRE_FALSE(TimingPlausible(s));

    s             = GoodStatus();
    s.totalPixels = 0xFFFF;
    REQUIRE_FALSE(TimingPlausible(s));

    // Blanking no longer fits in the total.
    s                 = GoodStatus();
    s.backPorchPixels = 8000;
    REQUIRE_FALSE(TimingPlausible(s));

    // Implausible pixel clock / frame rate.
    s               = GoodStatus();
    s.pixelClockKhz = 0;
    REQUIRE_FALSE(TimingPlausible(s));

    // Above the 600 MHz ceiling.
    s               = GoodStatus();
    s.pixelClockKhz = 700000;
    REQUIRE_FALSE(TimingPlausible(s));

    // Plausible clock, implausible frame rate (~1428 fps at 800x525).
    s                  = GoodStatus();
    s.activePixels     = 640;
    s.activeLines      = 480;
    s.totalPixels      = 800;
    s.totalLines       = 525;
    s.frontPorchPixels = 16;
    s.syncPixels       = 96;
    s.backPorchPixels  = 48;
    s.frontPorchLines  = 10;
    s.syncLines        = 2;
    s.backPorchLines   = 33;
    s.pixelClockKhz    = 600000;
    REQUIRE_FALSE(TimingPlausible(s));
}

TEST_CASE("TimingMatchesSnapshot: tolerates relative 0.5% pixel-clock jitter")
{
    const HealthSnapshot snap = HealthySnap();
    // 0.5% of 148490 = 742 kHz; a 1-2 kHz rounding difference is well inside.
    for (const uint32_t khz : { 148488u, 148489u, 148491u, 148492u, 148490u + 742u })
    {
        StatusInfo s    = GoodStatus();
        s.pixelClockKhz = khz;
        REQUIRE(TimingMatchesSnapshot(s, snap));
    }
    StatusInfo farOff    = GoodStatus();
    farOff.pixelClockKhz = 148490u + 743u;
    REQUIRE_FALSE(TimingMatchesSnapshot(farOff, snap));

    StatusInfo lowSide    = GoodStatus();
    lowSide.pixelClockKhz = 148490u - 743u;
    REQUIRE_FALSE(TimingMatchesSnapshot(lowSide, snap));
}

TEST_CASE("TimingMatchesSnapshot: cross-checks the two independent reads")
{
    const HealthSnapshot snap = HealthySnap();
    REQUIRE(TimingMatchesSnapshot(GoodStatus(), snap));

    auto s        = GoodStatus();
    s.totalPixels = 2000;
    REQUIRE_FALSE(TimingMatchesSnapshot(s, snap));

    s               = GoodStatus();
    s.pixelClockKhz = 150000;
    REQUIRE_FALSE(TimingMatchesSnapshot(s, snap));

    // An incomplete snapshot cannot confirm the timing.
    auto partial = HealthySnap();
    partial.regs.erase(K60(0x1E));
    REQUIRE_FALSE(TimingMatchesSnapshot(GoodStatus(), partial));
}

TEST_CASE("SnapshotConsistencyIssue: impossible combinations are detected")
{
    auto s = HealthySnap();
    REQUIRE(SnapshotConsistent(s));
    REQUIRE(SnapshotConsistencyIssue(s).empty());

    // H total out of range while RX is locked with an active clock.
    auto badHt = s;
    SetHt(badHt, 0xFFFF);
    REQUIRE_FALSE(SnapshotConsistent(badHt));
    REQUIRE(SnapshotConsistencyIssue(badHt).find("H total") != std::string::npos);

    auto badVt = s;
    SetVt(badVt, 0);
    REQUIRE_FALSE(SnapshotConsistent(badVt));
    REQUIRE(SnapshotConsistencyIssue(badVt).find("V total") != std::string::npos);

    // A high but representable frequency (19-bit field max) is not flagged.
    auto highKhz = s;
    SetKhz(highKhz, 524287);
    REQUIRE(SnapshotConsistent(highKhz));

    // Without RX lock the timing registers are not meaningful yet: no flag.
    auto unlocked            = badHt;
    unlocked.regs[K80(0x87)] = 0x28; // LvdsLock | CalDone, RxLock clear
    REQUIRE(SnapshotConsistent(unlocked));

    // A wrong chip ID is C01's business, not C04's.
    auto wrongId            = badHt;
    wrongId.regs[K60(0x00)] = 0x00;
    REQUIRE(SnapshotConsistent(wrongId));
}

TEST_CASE("C04 inconsistent snapshot: Degraded after 2 consecutive")
{
    SeededMonitor mon;
    auto bad = HealthySnap();
    SetHt(bad, 0xFFFF);                 // implausible H total
    const auto f1 = mon.Evaluate(bad);
    REQUIRE(std::none_of(f1.begin(), f1.end(), [] (const Finding &x) { return x.id == "C04"; }));
    const auto f2 = mon.Evaluate(bad);
    const auto it = std::find_if(f2.begin(), f2.end(), [] (const Finding &x) { return x.id == "C04"; });
    REQUIRE(it != f2.end());
    REQUIRE(it->severity == Severity::Degraded);
}

TEST_CASE("C04 one-shot: an inconsistent snapshot is Degraded immediately")
{
    LontiumConfig cfg;
    HealthMonitor mon(cfg, /*debounce*/ false);
    auto          bad = HealthySnap();
    SetVt(bad, 0);
    const auto f  = mon.Evaluate(bad);
    const auto it = std::find_if(f.begin(), f.end(), [] (const Finding &x) { return x.id == "C04"; });
    REQUIRE(it != f.end());
    REQUIRE(it->severity == Severity::Degraded);
    REQUIRE(WorstDegraded(f) == &*it);
}

TEST_CASE("corrupt reads: readsValid=false freezes the engine like a partial NACK")
{
    SeededMonitor mon;
    auto corrupt         = HealthySnap();
    corrupt.corruptReads = 1;
    corrupt.readsValid   = false;
    REQUIRE(mon.Evaluate(corrupt).empty());
}

TEST_CASE("AllFailed: an all-corrupt snapshot is not an unreachable/NACK device")
{
    HealthSnapshot corrupt;
    corrupt.totalReads   = kHealthReadsFailed;
    corrupt.failedReads  = 0;
    corrupt.corruptReads = kHealthReadsFailed;
    corrupt.readsValid   = false;
    REQUIRE_FALSE(corrupt.AllFailed()); // readable but unstable: DEGRADED, not UNREACHABLE

    HealthSnapshot silent;
    silent.totalReads  = kHealthReadsFailed;
    silent.failedReads = kHealthReadsFailed;
    silent.readsValid  = false;
    REQUIRE(silent.AllFailed());
}

TEST_CASE("ResetAfterReinit: debounce streaks are cleared")
{
    SeededMonitor mon;
    auto bad = SnapWith(K80(0x87), 0x28); // RxLock lost (C20)
    (void) mon.Evaluate(bad);           // streak 1
    (void) mon.Evaluate(bad);           // streak 2
    mon.ResetAfterReinit(HealthySnap());
    REQUIRE(mon.Evaluate(bad).empty()); // streak restarted at 1
}

TEST_CASE("ResetAfterReinit: re-seeds the format baseline, pending cleared")
{
    SeededMonitor mon;
    auto newfmt = HealthySnap();
    SetHt(newfmt, 2250);
    (void) mon.Evaluate(newfmt);
    (void) mon.Evaluate(newfmt);           // C31 pending
    REQUIRE(mon.FormatChangePending());
    mon.ResetAfterReinit(newfmt);          // our own reinit at the new format
    REQUIRE_FALSE(mon.FormatChangePending());
    REQUIRE(mon.Evaluate(newfmt).empty()); // baseline is 2250 now
}

TEST_CASE("no signal: C12-C17 stay silent even with worst-case bits")
{
    LontiumConfig cfg;
    HealthMonitor mon(cfg, false); // one-shot: everything fires immediately
    auto dead = SnapWith(K80(0x43), 0x00); // no CLK_DET: no signal
    dead.regs[K80(0x13)] = 0x08;   // hsync gone, but ECC live bit set
    dead.regs[K80(0x44)] = 0x77;   // HEW set, no stable, kHz hi = 7
    SetKhz(dead, 458752);
    const auto f = mon.Evaluate(dead);
    for (const auto &x : f)
        REQUIRE((x.id != "C12" && x.id != "C13" && x.id != "C14" && x.id != "C16" && x.id != "C17"));
}

TEST_CASE("baseline: a pre-lock snapshot does not seed (post-reset zero kHz)")
{
    LontiumConfig cfg;
    HealthMonitor mon(cfg);

    // First valid snapshot after a soft reset: the RX PLL is not locked yet
    // and the frequency counter reads zero.
    auto prelock = SnapWith(K80(0x87), 0x00);
    SetKhz(prelock, 0);
    SetVtime(prelock, 0);
    REQUIRE(mon.Evaluate(prelock).empty());

    // The locked snapshot seeds the baseline and is clean.
    auto locked = HealthySnap();
    REQUIRE(mon.Evaluate(locked).empty());

    // A kHz drift above 5% is now measured against the locked value (148490),
    // not against the pre-lock zero: 158000 is about 6.4% away.
    auto drift = HealthySnap();
    SetKhz(drift, 158000);
    const auto f   = EvalN(mon, drift, 5);
    const bool c16 = std::any_of(f.begin(), f.end(), [] (const Finding &x) { return x.id == "C16"; });
    REQUIRE(c16);
}

TEST_CASE("ResetAfterReinit: a pre-lock snapshot keeps the previous baseline")
{
    SeededMonitor mon;

    // The recovery snapshot: RX lock lost, kHz zero.
    auto prelock = SnapWith(K80(0x87), 0x00);
    SetKhz(prelock, 0);
    mon.ResetAfterReinit(prelock);

    // The baseline survived: a drift above 5% is still caught (158000 is
    // about 6.4% away).
    auto drift = HealthySnap();
    SetKhz(drift, 158000);
    const auto f   = EvalN(mon, drift, 5);
    const bool c16 = std::any_of(f.begin(), f.end(), [] (const Finding &x) { return x.id == "C16"; });
    REQUIRE(c16);
}

TEST_CASE("AcceptFormat and ResetAfterReinit ignore unstable-clock snapshots")
{
    SeededMonitor mon;

    auto unstable = SnapWith(K80(0x44), 0x02); // rx locked, but ClkStable clear
    SetKhz(unstable, 100000);
    SetHt(unstable, 3000);
    mon.AcceptFormat(unstable);
    mon.ResetAfterReinit(unstable);

    // The baseline must still be the stable 148490 kHz snapshot, so 158000
    // (~6.4% away) is still caught.
    auto drift = HealthySnap();
    SetKhz(drift, 158000);
    const auto f   = EvalN(mon, drift, 5);
    const bool c16 = std::any_of(f.begin(), f.end(), [] (const Finding &x) { return x.id == "C16"; });
    REQUIRE(c16);
}

TEST_CASE("baseline: an RX-locked but unstable clock snapshot does not seed")
{
    LontiumConfig cfg;
    HealthMonitor mon(cfg);

    auto unstable = SnapWith(K80(0x44), 0x02); // clock not stable
    SetKhz(unstable, 148490);
    REQUIRE(mon.Evaluate(unstable).empty());

    auto stable = HealthySnap();
    SetKhz(stable, 120000);
    REQUIRE(mon.Evaluate(stable).empty()); // seeds 120000, not 148490

    auto drift = HealthySnap();
    SetKhz(drift, 125000); // +4.2% from 120000, below 5%
    const auto f   = EvalN(mon, drift, 5);
    const bool c16 = std::any_of(f.begin(), f.end(), [] (const Finding &x) { return x.id == "C16"; });
    REQUIRE_FALSE(c16);
}

TEST_CASE("ResetAfterReinit: an all-NACK snapshot keeps the previous baseline")
{
    SeededMonitor mon;

    HealthSnapshot nack;
    nack.totalReads  = kHealthReadsFailed;
    nack.failedReads = kHealthReadsFailed;
    mon.ResetAfterReinit(nack);

    // Baseline intact: the next locked snapshot is clean, and the next drift
    // above 5% is caught.
    REQUIRE(mon.Evaluate(HealthySnap()).empty());
    auto drift = HealthySnap();
    SetKhz(drift, 158000);
    const auto f   = EvalN(mon, drift, 5);
    const bool c16 = std::any_of(f.begin(), f.end(), [] (const Finding &x) { return x.id == "C16"; });
    REQUIRE(c16);
}

TEST_CASE("C31: AcceptFormat makes the new format the baseline (no re-fire)")
{
    SeededMonitor mon;

    auto fmt = HealthySnap();
    SetHt(fmt, 2250);                       // Δ = 50
    (void) mon.Evaluate(fmt);               // 1st cycle
    REQUIRE(mon.Evaluate(fmt).size() == 1); // 2nd cycle: C31 fires
    REQUIRE(mon.FormatChangePending());

    // The recoverer re-applies the color config and accepts the format.
    mon.ConsumeFormatChange();
    mon.AcceptFormat(fmt);

    // 3rd and later cycles on the same (now accepted) format: no findings.
    for (int i = 0; i < 3; ++i)
        REQUIRE(mon.Evaluate(fmt).empty());
}

TEST_CASE("C41: the latch edge is reported once and re-arms after a reinit")
{
    SeededMonitor mon;

    auto vic = SnapWith(K60(0x41), 0x80); // VIC change latched

    REQUIRE(mon.Evaluate(vic).empty());     // 1st cycle (debounce 2)
    REQUIRE(mon.Evaluate(vic).size() == 1); // 2nd cycle: fires
    REQUIRE(mon.Evaluate(vic).empty());     // 3rd: muted until the latch clears

    // The re-init path clears the sticky latches (INT_CLR) and resets the
    // edge state, so a new VIC change fires again.
    mon.ResetAfterReinit(HealthySnap());
    REQUIRE(mon.Evaluate(vic).empty());
    const auto f = mon.Evaluate(vic);
    REQUIRE(f.size() == 1);
    REQUIRE(f[0].id == "C41");
}

TEST_CASE("one-shot mode: sticky latches are history, not a current degradation")
{
    LontiumConfig cfg;
    HealthMonitor mon(cfg, /*debounce*/ false);
    (void) mon.Evaluate(HealthySnap()); // seed

    auto latched = SnapWith(K60(0x40), 0x80); // RXPLL loss latched
    latched.regs[K60(0x41)] = 0x80; // VIC change latched
    latched.regs[K60(0x42)] = 0x40; // CDR loss latched
    const auto f            = mon.Evaluate(latched);
    REQUIRE(f.empty());
}

TEST_CASE("C24: unseeded baseline produces no drift finding")
{
    LontiumConfig cfg;
    HealthMonitor mon(cfg);
    // A never-locked chip: the first snapshot is pre-lock (kHz 0, no RX
    // lock), so the baseline is not seeded.
    auto prelock = SnapWith(K80(0x87), 0x00); // no RX lock
    prelock.regs[K80(0x43)] = 0x00; // no clock detect
    (void) mon.Evaluate(prelock);

    auto vco = SnapWith(K80(0x7F), 0x05);
    for (int i = 0; i < 3; ++i)
        REQUIRE(mon.Evaluate(vco).empty());
}

TEST_CASE("LinkUp requires both RX and LVDS lock bits (not either)")
{
    HealthSnapshot s  = HealthySnap();
    s.regs[K80(0x87)] = 0x10; // RX lock only
    REQUIRE_FALSE(LinkUp(s));
    s.regs[K80(0x87)] = 0x20; // LVDS lock only
    REQUIRE_FALSE(LinkUp(s));
    s.regs[K80(0x87)] = 0x30; // both locked
    REQUIRE(LinkUp(s));
    s.regs[K80(0x87)] = 0x00; // neither
    REQUIRE_FALSE(LinkUp(s));
}

TEST_CASE("C50: alternating single-register flips never escalate to Recover")
{
    // A noisy I2C bus flips one critical register per snapshot, alternating
    // between two. No single register drifts in two consecutive snapshots,
    // so the finding stays Warn.
    SeededMonitor mon;
    auto flipA = SnapWith(K60(0x04), 0xE3); // RegClkGates, one bit off (expected 0xE2)
    auto flipB = SnapWith(K60(0x5C), 0x00); // LvdsOutput (expected 0x01)

    for (int i = 0; i < 6; ++i)
    {
        const auto f = mon.Evaluate(i % 2 == 0 ? flipA : flipB);
        for (const auto &x : f)
            if (x.id == "C50")
                REQUIRE(x.severity < Severity::Recover);
    }
}

TEST_CASE("EvaluationScope::Resident skips Warn-only diagnostics, Full keeps them")
{
    LontiumConfig cfg;
    auto edid = SnapWith(K80(0x91), 0x00); // EDID shadow invalid: C42 Warn after 3

    HealthMonitor full(cfg);
    (void) full.Evaluate(edid); // seed baseline
    const auto fullFindings = EvalN(full, edid, 3);
    REQUIRE(fullFindings.size() == 1);
    REQUIRE(fullFindings[0].id == "C42");
    REQUIRE(fullFindings[0].severity == Severity::Warn);

    HealthMonitor resident(cfg);
    std::vector<Finding> resFindings;
    for (int i = 0; i < 4; ++i)
        resFindings = resident.Evaluate(edid, HealthMonitor::EvaluationScope::Resident);
    REQUIRE(resFindings.empty());
}

TEST_CASE("EvaluationScope::Resident keeps every actionable finding")
{
    {
        LontiumConfig cfg;
        HealthMonitor resident(cfg);
        (void) resident.Evaluate(HealthySnap(), HealthMonitor::EvaluationScope::Resident);
        auto noclk = SnapWith(K80(0x43), 0x00);
        std::vector<Finding> f;
        for (int i = 0; i < 3; ++i)
            f = resident.Evaluate(noclk, HealthMonitor::EvaluationScope::Resident);
        REQUIRE(f.size() == 1);
        REQUIRE(f[0].id == "C10");
        REQUIRE(f[0].severity == Severity::Degraded);
    }
    {
        LontiumConfig cfg;
        HealthMonitor resident(cfg);
        (void) resident.Evaluate(HealthySnap(), HealthMonitor::EvaluationScope::Resident);
        auto drift = SnapWith(K60(0xA0), 0x10); // critical invariant drift: C50 Recover after 2
        REQUIRE(resident.Evaluate(drift, HealthMonitor::EvaluationScope::Resident).empty());
        const auto f = resident.Evaluate(drift, HealthMonitor::EvaluationScope::Resident);
        REQUIRE(f.size() == 1);
        REQUIRE(f[0].id == "C50");
        REQUIRE(f[0].severity == Severity::Recover);
    }
}

TEST_CASE("EvaluationScope::Resident still sets the format-change latch")
{
    LontiumConfig cfg;
    HealthMonitor resident(cfg);
    (void) resident.Evaluate(HealthySnap(), HealthMonitor::EvaluationScope::Resident);
    auto fmt = SnapWith(K60(0x1E), 0x08);
    fmt.regs[K60(0x1F)] = 0xA0; // HTotal 2208: >5 pixels from 2200
    REQUIRE_FALSE(resident.FormatChangePending());
    (void) resident.Evaluate(fmt, HealthMonitor::EvaluationScope::Resident);
    REQUIRE(resident.Evaluate(fmt, HealthMonitor::EvaluationScope::Resident).size() >= 1);
    REQUIRE(resident.FormatChangePending());
}
