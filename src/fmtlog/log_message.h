#pragma once

#include <stdint.h>
#include "common.h"
#include "level.h"

namespace fmtlog
{
    // Microseconds since boot.
    using Timestamp = uint64_t;

    // Monotonic uptime since boot. Defaults to Arduino micros() under ARDUINO
    Timestamp micros();

    // Call site location. Empty (line == 0) when omitted.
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

    // One log call after the user format string has been applied.
    // payload points into Logger's stack buffer and is valid only during Sink::log().
    struct LogMessage
    {
        Level level;
        Timestamp time;
        SourceLocation source;
        string_view_t payload;
    };

} // namespace fmtlog
