#pragma once

#include <string>

/**
 * @brief Log severity levels used by the .scl (JSON Lines) logger.
 */
enum class LogLevel
{
    Trace,
    Debug,
    Info,
    Warn,
    Error
};

/**
 * @brief Formats one .scl JSON Lines record without the trailing newline.
 *
 * The record has the webLogViewer schema:
 * `{ "Logger": "...", "Time": "YYYY-MM-DD HH:MM:SS.ffff", "Level": "...",
 * "Message": "..." }`. String fields are JSON-escaped.
 *
 * @param level   Severity mapped to TRACE/DEBUG/INFO/WARN/ERROR.
 * @param logger  Dot-separated logger hierarchy (for example
 *                "Lontium.Recoverer.i2c-4").
 * @param message Human-readable message text.
 * @return One JSON object string (no trailing newline).
 */
[[nodiscard]] std::string SclLogLine (LogLevel level, const std::string &logger, const std::string &message);

/**
 * @brief Writes one .scl JSON Lines record to stderr.
 *
 * stderr is used because the init script redirects the resident recoverer's
 * stderr into /var/log/lontium-recover.log. A process-wide mutex keeps lines
 * from interleaving.
 */
void SclLog (LogLevel level, const std::string &logger, const std::string &message);
