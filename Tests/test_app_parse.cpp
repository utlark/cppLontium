// Native unit tests for command-line parsing (App::Parse, pure logic).
//
// Build and run on host x86 without CMake. See test_health_engine.cpp.
// Add Source/App.cpp and the driver translation units (plus Source/Log.cpp)
// to the link line.

#include <array>
#include <vector>

#include <catch.hpp>

#include "App.h"

namespace
{

// Runs App::Parse on a fixed argument vector.
App::Config Parse (const std::array<const char *, 8> &args)
{
    std::vector<const char *> argv;
    for (const auto *a : args)
        if (a)
            argv.push_back(a);
    return App::Parse(static_cast<int>(argv.size()), const_cast<char **>(argv.data()));
}

} // namespace

TEST_CASE("--version and --help short-circuit the parsing")
{
    const auto v = Parse({ "lontium-config", "--version", nullptr });
    REQUIRE(v.version);

    const auto h = Parse({ "lontium-config", "--help", nullptr });
    REQUIRE_FALSE(h.help.empty());
}

TEST_CASE("a missing --dev is rejected")
{
    REQUIRE_THROWS_AS(Parse({ "lontium-config", nullptr }), std::invalid_argument);
}

TEST_CASE("work mode selection")
{
    REQUIRE(Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--check", nullptr }).workMode == App::WorkMode::Check);
    REQUIRE(Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--info", nullptr }).workMode == App::WorkMode::Info);
    REQUIRE(Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--dump", nullptr }).workMode == App::WorkMode::Dump);
    REQUIRE(Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--recover", nullptr }).workMode == App::WorkMode::Recover);
    REQUIRE(Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--recover-once", nullptr }).workMode == App::WorkMode::RecoverOnce);
    REQUIRE(Parse({ "lontium-config", "--dev", "/dev/i2c-2", nullptr }).workMode == App::WorkMode::Init);
}

TEST_CASE("--test level selection and validation")
{
    const auto quick = Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--test", "quick", nullptr });
    REQUIRE(quick.workMode == App::WorkMode::Test);
    REQUIRE(quick.testLevel == "quick");

    const auto deep = Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--test", "deep", nullptr });
    REQUIRE(deep.testLevel == "deep");

    REQUIRE_THROWS_AS(Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--test", "bogus", nullptr }), std::invalid_argument);
}

TEST_CASE("defaults: reset pin, EDID blob, rate limits")
{
    const auto cfg = Parse({ "lontium-config", "--dev", "/dev/i2c-2", nullptr });
    REQUIRE(cfg.resetPin == "154");
    REQUIRE(cfg.edid == "1920x1080");
    REQUIRE(cfg.edidData.size() == 256);
    REQUIRE(cfg.recoverWindowSec == 10);
    REQUIRE(cfg.recoverMax == 3);
}

TEST_CASE("reset pin validation: integer 0-999")
{
    REQUIRE_THROWS_AS(Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--reset-pin", "abc", nullptr }), std::invalid_argument);
    REQUIRE_THROWS_AS(Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--reset-pin", "1000", nullptr }), std::invalid_argument);
    REQUIRE(Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--reset-pin", "0", nullptr }).resetPin == "0");
}

TEST_CASE("EDID selection: unknown name rejected, 1024x768 switches the conversion mode")
{
    REQUIRE_THROWS_AS(Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--edid", "800x600", nullptr }), std::invalid_argument);

    const auto vga = Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--edid", "1024x768", nullptr });
    REQUIRE(vga.edidData.size() == 256);
    REQUIRE(vga.lontiumConfig.cpConvertMode == CpConvertMode::SDPC);
}

TEST_CASE("multiple --dev paths accumulate in order")
{
    const auto cfg = Parse({ "lontium-config", "--dev", "/dev/i2c-2", "--dev", "/dev/i2c-4", nullptr });
    REQUIRE(cfg.devices == std::vector<std::string> { "/dev/i2c-2", "/dev/i2c-4" });
}

TEST_CASE("--help prints usage and exits successfully")
{
    char  arg0[] = "lontium-config";
    char  arg1[] = "--help";
    char *argv[] = { arg0, arg1 };
    App   app(2, argv);
    REQUIRE(app.Run() == 0);
}
