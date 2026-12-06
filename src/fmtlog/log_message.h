#pragma once

#include <stdint.h>
#include "common.h"
#include "level.h"

#ifndef FMT_LOG_NOW
#if defined(ARDUINO)
#include <Arduino.h>
#define FMT_LOG_NOW millis
#else
#error "FormatLog requires ARDUINO for the default clock. Define FMT_LOG_NOW to supply a custom timestamp."
#endif
#endif

#ifndef FMT_LOG_TIMESTAMP_TYPE
#define FMT_LOG_TIMESTAMP_TYPE uint32_t
#endif

namespace fmtlog
{
    using Timestamp = FMT_LOG_TIMESTAMP_TYPE;

    inline Timestamp now()
    {
        return static_cast<Timestamp>(FMT_LOG_NOW());
    }

    struct SourceLocation
    {
        const char *file;
        int line;
        const char *function;

        constexpr SourceLocation() : file(""), line(0), function("") {}
        constexpr SourceLocation(const char *file, int line, const char *function)
            : file(file), line(line), function(function) {}

        constexpr bool empty() const { return line == 0; }
    };

    struct LogMessage
    {
        Level level;
        Timestamp time;
        SourceLocation source;
        string_view_t payload;
    };

} // namespace fmtlog
