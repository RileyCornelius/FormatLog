#pragma once

#include <stdint.h>
#include "common.h"

namespace fmtlog
{
    enum class Level : uint8_t
    {
        Trace = FMT_LOG_LEVEL_TRACE,
        Debug = FMT_LOG_LEVEL_DEBUG,
        Info = FMT_LOG_LEVEL_INFO,
        Warn = FMT_LOG_LEVEL_WARN,
        Error = FMT_LOG_LEVEL_ERROR,
        Critical = FMT_LOG_LEVEL_CRITICAL,
        Off = FMT_LOG_LEVEL_OFF,
    };

    enum class LevelText : uint8_t
    {
        None = FMT_LOG_LEVEL_TEXT_NONE,
        Letter = FMT_LOG_LEVEL_TEXT_LETTER, // "T"
        Short = FMT_LOG_LEVEL_TEXT_SHORT,   // "TRAC"
        Full = FMT_LOG_LEVEL_TEXT_FULL,     // "TRACE"
    };

    inline string_view_t levelName(Level level, LevelText text)
    {
        static const char *const names[3][6] = {
            {"T", "D", "I", "W", "E", "C"},
            {"TRAC", "DBUG", "INFO", "WARN", "EROR", "CRIT"},
            {"TRACE", "DEBUG", "INFO", "WARN", "ERROR", "CRITICAL"},
        };

        const uint8_t row = static_cast<uint8_t>(text);
        const uint8_t column = static_cast<uint8_t>(level);
        if (row == 0 || row > 3 || column >= 6)
        {
            return string_view_t(); // None or invalid level
        }
        return string_view_t(names[row - 1][column]);
    }

} // namespace fmtlog
