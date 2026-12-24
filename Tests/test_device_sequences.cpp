// Native unit tests for the register-sequence cores (KickPllsCore, StableGate).
//
// Build and run on host x86 without CMake:
//   g++ -std=c++17 -I Include -I ThirdParty
//       Tests/catch_main.cpp Tests/test_device_sequences.cpp
//       Source/LontiumDevice.cpp Source/I2cDevice.cpp Source/GpioDevice.cpp
//       Source/LontiumHealth.cpp Source/Log.cpp -o /tmp/opencode/sequence_tests
//   /tmp/opencode/sequence_tests

#include <algorithm>
#include <utility>
#include <vector>

#include <catch.hpp>

#include "LontiumDevice.h"

TEST_CASE("KickPllsCore: only the LVDS PLL (0x0E bit1) is pulsed; the RX side is untouched")
{
    std::vector<std::pair<uint8_t, uint8_t>> writes;
    LontiumDevice::KickPllsCore([&] (const uint8_t reg, const uint8_t value) {
        writes.emplace_back(reg, value);
    });
    REQUIRE(writes.size() == 2);
    REQUIRE(writes[0] == std::make_pair(static_cast<uint8_t>(0x0E), static_cast<uint8_t>(0xFD))); // LVDS PLL in reset
    REQUIRE(writes[1] == std::make_pair(static_cast<uint8_t>(0x0E), static_cast<uint8_t>(0xFF))); // released
    for (const auto &w : writes)
        REQUIRE(w.first == 0x0E); // no 0x09/0x0A: a kick must not force RX re-acquisition
}

TEST_CASE("StableGate: both flags in the same poll (two reads), N consecutive, one miss resets the streak")
{
    // Scripted register reads: (0x44 value, 0x13 value) per poll; the last
    // entry repeats (timeout case). StableGate reads 0x44 then 0x13 in each
    // poll, so the script index advances once per completed pair.
    auto gate = [] (const std::vector<std::pair<uint8_t, uint8_t>> &script, const int consec, const int timeoutMs) {
        int poll = 0;
        return LontiumDevice::StableGate(
            [&] (const uint8_t reg) -> uint8_t {
                const auto &s = script[std::min(poll, static_cast<int>(script.size()) - 1)];
                if (reg == 0x13)
                    ++poll; // advance after the (0x44, 0x13) pair
                return reg == 0x44 ? s.first : s.second;
            },
            timeoutMs, 1, consec);
    };

    const std::pair<uint8_t, uint8_t> up{0x08, 0x01};   // 0x44.3 set, 0x13.0 set
    const std::pair<uint8_t, uint8_t> down{0x00, 0x00};

    // Four consecutive up polls pass a gate of 4.
    REQUIRE(gate({down, up, up, up, up}, 4, 500));
    // A broken sample in the middle resets the streak: 4 more up polls needed.
    REQUIRE(gate({up, up, down, up, up, up, up}, 4, 500));
    // Only one flag up never passes.
    REQUIRE_FALSE(gate({{0x08, 0x00}}, 2, 500));
    // Neither flag up: bounded timeout, false.
    REQUIRE_FALSE(gate({down}, 2, 500));
}
