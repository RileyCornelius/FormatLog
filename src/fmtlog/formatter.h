#pragma once

#include <stdint.h>
#include "common.h"
#include "level.h"
#include "log_message.h"

namespace fmtlog
{
    /**----------------------------------------------------------------------------------
     * Formatter (seam)
     *
     * Appends one complete line (preamble + payload + FMT_LOG_EOL) to dest.
     *
     * Adapters:
     *   PreambleFormatter   fixed layout configured by PreambleOptions (v2.0)
     *   PatternFormatter    percent-sign pattern strings               (future)
     *   user subclass       custom formatting                          (future)
     *
     * format() is const and stateless so one formatter can serve multiple sinks safely.
     *---------------------------------------------------------------------------------*/
    class Formatter
    {
    public:
        virtual ~Formatter() = default;

        virtual void format(const LogMessage &message, memory_buf_t &dest) const = 0;
    };

    enum class TimeFormat : uint8_t
    {
        None = FMT_LOG_TIME_NONE,
        Millis = FMT_LOG_TIME_MILLIS,
        Micros = FMT_LOG_TIME_MICROS,
    };

    enum class SourceFormat : uint8_t
    {
        None = FMT_LOG_SOURCE_NONE,
        File = FMT_LOG_SOURCE_FILE,
        FileLine = FMT_LOG_SOURCE_FILE_LINE,
        FileLineFunction = FMT_LOG_SOURCE_FILE_LINE_FUNCTION,
    };

    // Defaults come from the FMT_LOG_PREAMBLE_* and FMT_LOG_COLOR macros.
    // Line ending is controlled globally by FMT_LOG_EOL.
    struct PreambleOptions
    {
        TimeFormat time = static_cast<TimeFormat>(FMT_LOG_PREAMBLE_TIME);
        LevelText level = static_cast<LevelText>(FMT_LOG_PREAMBLE_LEVEL);
        SourceFormat source = static_cast<SourceFormat>(FMT_LOG_PREAMBLE_SOURCE);
        bool color = FMT_LOG_COLOR != 0;
    };

    class PreambleFormatter : public Formatter
    {
    public:
        PreambleFormatter() = default;
        explicit PreambleFormatter(const PreambleOptions &options);

        void format(const LogMessage &message, memory_buf_t &dest) const override;

        const PreambleOptions &options() const;
        // Setup-time only; not synchronized with concurrent format() calls.
        void setOptions(const PreambleOptions &options);

    private:
        PreambleOptions _options;
    };

    // Shared PreambleFormatter with default PreambleOptions.
    const Formatter &defaultFormatter();

} // namespace fmtlog
