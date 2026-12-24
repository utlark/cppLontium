#include "Log.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <mutex>
#include <string>

namespace
{

const char *LevelName (const LogLevel level)
{
    switch (level)
    {
        case LogLevel::Trace:
            return "TRACE";
        case LogLevel::Debug:
            return "DEBUG";
        case LogLevel::Info:
            return "INFO";
        case LogLevel::Warn:
            return "WARN";
        case LogLevel::Error:
            return "ERROR";
    }
    return "INFO";
}

std::string JsonEscape (const std::string &text)
{
    std::string out;
    out.reserve(text.size() + 8);
    for (const char raw : text)
    {
        switch (const auto c = static_cast<unsigned char>(raw))
        {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\b':
                out += "\\b";
                break;
            case '\f':
                out += "\\f";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (c < 0x20)
                {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04X", static_cast<unsigned>(c));
                    out += buf;
                }
                else
                    out += raw;
                break;
        }
    }
    return out;
}

std::string Timestamp ()
{
    const auto        now  = std::chrono::system_clock::now();
    const auto        secs = std::chrono::time_point_cast<std::chrono::seconds>(now);
    const auto        us   = std::chrono::duration_cast<std::chrono::microseconds>(now - secs).count();
    const std::time_t t    = std::chrono::system_clock::to_time_t(now);

    std::tm tm {};
    localtime_r(&t, &tm);

    char date[24];
    std::strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", &tm);

    char buf[48];
    std::snprintf(buf, sizeof buf, "%s.%04d", date, static_cast<int>(us / 100));
    return buf;
}

std::mutex &LogMutex ()
{
    static std::mutex m;
    return m;
}

} // namespace

std::string SclLogLine (const LogLevel level, const std::string &logger, const std::string &message)
{
    return R"({ "Logger": ")" + JsonEscape(logger) + R"(", "Time": ")" + Timestamp() + R"(", "Level": ")" + LevelName(level) + R"(", "Message": ")" + JsonEscape(message) + "\" }";
}

void SclLog (const LogLevel level, const std::string &logger, const std::string &message)
{
    std::lock_guard guard(LogMutex());
    std::cerr << SclLogLine(level, logger, message) << '\n';
    std::cerr.flush();
}
