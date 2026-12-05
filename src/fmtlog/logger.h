#pragma once

#include <array>
#include <stddef.h>
#include "common.h"
#include "level.h"
#include "log_message.h"
#include "sink.h"

namespace fmtlog
{
    /**----------------------------------------------------------------------------------
     * Logger
     *
     * Instantiable front-end module. Filters by level, formats the user payload once
     * into a stack memory_buf_t, stamps now(), and dispatches LogMessage to each
     * attached Sink. Each Sink synchronizes its own hardware transport.
     *
     * Sinks are borrowed, never owned: the caller keeps them alive while attached.
     * Call addSink() and removeSink() during setup before concurrent logging begins.
     *---------------------------------------------------------------------------------*/
    class Logger
    {
    public:
        Logger();

        Logger(const Logger &) = delete;
        Logger &operator=(const Logger &) = delete;

        // Setup-time only. Returns false if already attached or FMT_LOG_MAX_SINKS is full.
        bool addSink(Sink &sink);
        // Setup-time only. Returns false if not attached.
        bool removeSink(Sink &sink);

        void setLevel(Level level);
        Level level() const;
        // Returns true when level != Level::Off && level >= _level.
        bool shouldLog(Level level) const;

        void setFlushLevel(Level level);
        Level flushLevel() const;

        void flush();

        // Main entry points used by FMT_LOG_* / LOG_* call macros.
        template <typename... Args>
        void log(Level level, const SourceLocation &source, format_string_t<Args...> format, Args &&...args);

        template <typename T>
        void log(Level level, const SourceLocation &source, const T &value);

        // Direct level helpers without source location.
        template <typename... Args>
        void trace(format_string_t<Args...> format, Args &&...args);
        template <typename T>
        void trace(const T &value);

        template <typename... Args>
        void debug(format_string_t<Args...> format, Args &&...args);
        template <typename T>
        void debug(const T &value);

        template <typename... Args>
        void info(format_string_t<Args...> format, Args &&...args);
        template <typename T>
        void info(const T &value);

        template <typename... Args>
        void warn(format_string_t<Args...> format, Args &&...args);
        template <typename T>
        void warn(const T &value);

        template <typename... Args>
        void error(format_string_t<Args...> format, Args &&...args);
        template <typename T>
        void error(const T &value);

        template <typename... Args>
        void critical(format_string_t<Args...> format, Args &&...args);
        template <typename T>
        void critical(const T &value);

        // Raw output without preamble (written through Sink::write, independent of log level).
        template <typename... Args>
        void print(format_string_t<Args...> format, Args &&...args);
        template <typename T>
        void print(const T &value);

        void println();
        template <typename... Args>
        void println(format_string_t<Args...> format, Args &&...args);
        template <typename T>
        void println(const T &value);

    private:
        void dispatch(Level level, const SourceLocation &source, string_view_t payload);
        void dispatchRaw(string_view_t text);

        std::array<Sink *, FMT_LOG_MAX_SINKS> _sinks;
        size_t _sinkCount;
        Level _level;
        Level _flushLevel;
    };

} // namespace fmtlog
