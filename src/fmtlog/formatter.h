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

    // Renders "[time][LEVEL][file:line] payload", optionally wrapped in an ANSI level color.
    class PreambleFormatter : public Formatter
    {
    public:
        PreambleFormatter();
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

    namespace detail
    {
        inline string_view_t levelColor(Level level)
        {
            switch (level)
            {
            case Level::Trace:
                return "\033[1;37m";
            case Level::Debug:
                return "\033[1;32m";
            case Level::Info:
                return "\033[1;36m";
            case Level::Warn:
                return "\033[1;33m";
            case Level::Error:
            case Level::Critical:
                return "\033[1;91m";
            default:
                return "\033[0m";
            }
        }

        inline string_view_t colorReset()
        {
            return "\033[0m";
        }

        inline string_view_t fileStem(const char *path)
        {
            if (path == nullptr)
            {
                return string_view_t();
            }
            const char *start = path;
            const char *dot = nullptr;
            const char *end = path;
            for (; *end != '\0'; ++end)
            {
                if (*end == '/' || *end == '\\')
                {
                    start = end + 1;
                    dot = nullptr;
                }
                else if (*end == '.')
                {
                    dot = end;
                }
            }
            const char *stop = dot != nullptr && dot != start ? dot : end;
            return string_view_t(start, static_cast<size_t>(stop - start));
        }
    } // namespace detail

    inline PreambleFormatter::PreambleFormatter() : _options() {}

    inline PreambleFormatter::PreambleFormatter(const PreambleOptions &options) : _options(options) {}

    inline void PreambleFormatter::format(const LogMessage &message, memory_buf_t &dest) const
    {
        if (_options.color)
        {
            fmtlog::append(dest, detail::levelColor(message.level));
        }

        const size_t preambleStart = dest.size();

        if (_options.time == TimeFormat::Millis)
        {
            fmtlog::format_to(dest, "[{:7}]", message.time / 1000);
        }
        else if (_options.time == TimeFormat::Micros)
        {
            fmtlog::format_to(dest, "[{:10}]", message.time);
        }

        const string_view_t name = levelName(message.level, _options.level);
        if (name.size() != 0)
        {
            fmtlog::append(dest, "[");
            fmtlog::append(dest, name);
            fmtlog::append(dest, "]");
        }

        const SourceLocation &source = message.source;
        if (_options.source != SourceFormat::None && !source.empty())
        {
            if (_options.source == SourceFormat::File)
            {
                fmtlog::format_to(dest, "[{}]", detail::fileStem(source.file));
            }
            else if (_options.source == SourceFormat::FileLineFunction && source.function != nullptr && source.function[0] != '\0')
            {
                fmtlog::format_to(dest, "[{}:{} {}()]", detail::fileStem(source.file), source.line, string_view_t(source.function));
            }
            else
            {
                fmtlog::format_to(dest, "[{}:{}]", detail::fileStem(source.file), source.line);
            }
        }

        if (dest.size() != preambleStart)
        {
            fmtlog::append(dest, " ");
        }

        fmtlog::append(dest, message.payload);

        if (_options.color)
        {
            fmtlog::append(dest, detail::colorReset());
        }
        fmtlog::append(dest, FMT_LOG_EOL);
    }

    inline const PreambleOptions &PreambleFormatter::options() const
    {
        return _options;
    }

    inline void PreambleFormatter::setOptions(const PreambleOptions &options)
    {
        _options = options;
    }

    inline const Formatter &defaultFormatter()
    {
        static const PreambleFormatter formatter;
        return formatter;
    }

} // namespace fmtlog
