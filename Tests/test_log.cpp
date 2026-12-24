// Native unit tests for the .scl JSON Lines logger (SclLog/SclLogLine).
//
// Build and run on host x86 without CMake:
//   g++ -std=c++17 -Wall -Wextra -I Include -I ThirdParty
//       Tests/catch_main.cpp Tests/test_log.cpp Source/Log.cpp
//       -o /tmp/opencode/log_tests
//   /tmp/opencode/log_tests

#include <catch.hpp>

#include <regex>
#include <string>

#include "Log.h"

TEST_CASE("SclLogLine: emits one JSON object with all .scl fields")
{
    const std::string line = SclLogLine(LogLevel::Info, "Lontium.Recoverer.i2c-4", "hello");
    REQUIRE(line.front() == '{');
    REQUIRE(line.back() == '}');
    REQUIRE(line.find("\"Logger\": \"Lontium.Recoverer.i2c-4\"") != std::string::npos);
    REQUIRE(line.find("\"Level\": \"INFO\"") != std::string::npos);
    REQUIRE(line.find("\"Message\": \"hello\"") != std::string::npos);

    // Time: YYYY-MM-DD HH:MM:SS.ffff (4 fractional digits).
    const std::regex time_re(R"re("Time": "([0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2}\.[0-9]{4})")re");
    REQUIRE(std::regex_search(line, time_re));
}

TEST_CASE("SclLogLine: maps all levels")
{
    REQUIRE(SclLogLine(LogLevel::Trace, "L", "m").find("\"Level\": \"TRACE\"") != std::string::npos);
    REQUIRE(SclLogLine(LogLevel::Debug, "L", "m").find("\"Level\": \"DEBUG\"") != std::string::npos);
    REQUIRE(SclLogLine(LogLevel::Info, "L", "m").find("\"Level\": \"INFO\"") != std::string::npos);
    REQUIRE(SclLogLine(LogLevel::Warn, "L", "m").find("\"Level\": \"WARN\"") != std::string::npos);
    REQUIRE(SclLogLine(LogLevel::Error, "L", "m").find("\"Level\": \"ERROR\"") != std::string::npos);
}

TEST_CASE("SclLogLine: escapes quotes, backslashes and control characters")
{
    const std::string msg  = "q\" b\\ n\n t\t r\r ctrl\x01";
    const std::string line = SclLogLine(LogLevel::Warn, "L.\"x\"", msg);
    REQUIRE(line.find("\"Logger\": \"L.\\\"x\\\"\"") != std::string::npos);
    REQUIRE(line.find("\"Message\": \"q\\\" b\\\\ n\\n t\\t r\\r ctrl\\u0001\"") != std::string::npos);
    // Exactly one embedded newline terminator is added by SclLog, never by SclLogLine.
    REQUIRE(line.find('\n') == std::string::npos);
}
