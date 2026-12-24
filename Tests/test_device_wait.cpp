// Native unit tests for the bounded condition-wait primitive
// LontiumDevice::WaitFor.
//
// Build and run on host x86 without CMake:
//   g++ -std=c++17 -I Include -I ThirdParty
//       Tests/catch_main.cpp Tests/test_device_wait.cpp
//       Source/LontiumDevice.cpp Source/I2cDevice.cpp Source/GpioDevice.cpp
//       Source/LontiumHealth.cpp Source/Log.cpp -o /tmp/opencode/wait_tests
//   /tmp/opencode/wait_tests

#include <catch.hpp>

#include "LontiumDevice.h"

TEST_CASE("WaitFor: true as soon as the condition holds")
{
    int calls = 0;
    REQUIRE(LontiumDevice::WaitFor([&] { return ++calls >= 3; }, 1000, 1));
    REQUIRE(calls == 3);
}

TEST_CASE("WaitFor: bounded — false on timeout, not infinite")
{
    int        calls = 0;
    const bool ok    = LontiumDevice::WaitFor([&] { ++calls; return false; }, 50, 10);
    REQUIRE_FALSE(ok);
    REQUIRE(calls >= 1);  // it polled (not zero)
    REQUIRE(calls <= 10); // bounded (not a hang)
}

TEST_CASE("WaitFor: a throwing condition is 'not ready', kept to the timeout")
{
    int        calls = 0;
    const bool ok    = LontiumDevice::WaitFor([&] {
        if (++calls < 3)
            throw std::runtime_error("NACK");
        return true;
    },
                                              1000, 1);
    REQUIRE(ok); // recovers after the transient NACKs
}
