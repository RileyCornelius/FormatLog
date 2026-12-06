#pragma once

#include <stdint.h>
#include "common.h"
#include "level.h"

#if defined(ESP_PLATFORM)
#include "esp_timer.h"
#elif defined(ARDUINO)
#include <Arduino.h>
#else
#include <chrono>
#endif

namespace fmtlog
{
    // Microseconds since boot.
    using Timestamp = uint64_t;

    inline Timestamp now()
    {
#if defined(ESP_PLATFORM)
        return static_cast<Timestamp>(esp_timer_get_time());
#elif defined(ARDUINO)
        return static_cast<Timestamp>(micros());
#else
        return static_cast<Timestamp>(std::chrono::duration_cast<std::chrono::microseconds>(
                                          std::chrono::steady_clock::now().time_since_epoch())
                                          .count());
#endif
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
