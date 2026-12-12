#pragma once

#include "config.h"
#include "common.h"
#include "level.h"
#include "log_message.h"
#include "formatter.h"
#include "mutex.h"
#include "sink.h"
#include "logger.h"

#if defined(ARDUINO)
#include "sinks/print_sink.h"
#endif

/**--------------------------------------------------------------------------------------
 * Default logger
 *-------------------------------------------------------------------------------------*/

namespace fmtlog
{
    inline Logger &defaultLogger()
    {
        static Logger logger;
        return logger;
    }

    template <typename... Args>
    inline void trace(format_string_t<Args...> format, Args &&...args)
    {
        defaultLogger().trace(format, std::forward<Args>(args)...);
    }

    template <typename T>
    inline void trace(const T &value)
    {
        defaultLogger().trace(value);
    }

    template <typename... Args>
    inline void debug(format_string_t<Args...> format, Args &&...args)
    {
        defaultLogger().debug(format, std::forward<Args>(args)...);
    }

    template <typename T>
    inline void debug(const T &value)
    {
        defaultLogger().debug(value);
    }

    template <typename... Args>
    inline void info(format_string_t<Args...> format, Args &&...args)
    {
        defaultLogger().info(format, std::forward<Args>(args)...);
    }

    template <typename T>
    inline void info(const T &value)
    {
        defaultLogger().info(value);
    }

    template <typename... Args>
    inline void warn(format_string_t<Args...> format, Args &&...args)
    {
        defaultLogger().warn(format, std::forward<Args>(args)...);
    }

    template <typename T>
    inline void warn(const T &value)
    {
        defaultLogger().warn(value);
    }

    template <typename... Args>
    inline void error(format_string_t<Args...> format, Args &&...args)
    {
        defaultLogger().error(format, std::forward<Args>(args)...);
    }

    template <typename T>
    inline void error(const T &value)
    {
        defaultLogger().error(value);
    }

    template <typename... Args>
    inline void critical(format_string_t<Args...> format, Args &&...args)
    {
        defaultLogger().critical(format, std::forward<Args>(args)...);
    }

    template <typename T>
    inline void critical(const T &value)
    {
        defaultLogger().critical(value);
    }

    template <typename... Args>
    inline void print(format_string_t<Args...> format, Args &&...args)
    {
        defaultLogger().print(format, std::forward<Args>(args)...);
    }

    template <typename T>
    inline void print(const T &value)
    {
        defaultLogger().print(value);
    }

    template <typename... Args>
    inline void println(format_string_t<Args...> format, Args &&...args)
    {
        defaultLogger().println(format, std::forward<Args>(args)...);
    }

    template <typename T>
    inline void println(const T &value)
    {
        defaultLogger().println(value);
    }

    inline void println()
    {
        defaultLogger().println();
    }

#if defined(ARDUINO)
    template <typename T, T &serial>
    inline PrintSink &serialSink()
    {
        static PrintSink sink(serial);
        return sink;
    }
#endif

} // namespace fmtlog

/**--------------------------------------------------------------------------------------
 * Call-site macros (native FMT_LOG_* prefix)
 *-------------------------------------------------------------------------------------*/

// Target logger for all FMT_LOG_* and LOG_* macros. Override to route to another Logger.
#ifndef FMT_LOG_LOGGER
#define FMT_LOG_LOGGER fmtlog::defaultLogger()
#endif

#if FMT_LOG_SOURCE_LOCATION
#define FMT_LOG_CALL(level, ...) FMT_LOG_LOGGER.log(fmtlog::SourceLocation(__FILE__, __LINE__, __FUNCTION__), level, __VA_ARGS__)
#else
#define FMT_LOG_CALL(level, ...) FMT_LOG_LOGGER.log(fmtlog::SourceLocation(), level, __VA_ARGS__)
#endif

// Levels below FMT_LOG_ACTIVE_LEVEL compile to nothing; arguments are not evaluated.
#if FMT_LOG_ACTIVE_LEVEL <= FMT_LOG_LEVEL_TRACE
#define FMT_LOG_TRACE(...) FMT_LOG_CALL(fmtlog::Level::Trace, __VA_ARGS__)
#else
#define FMT_LOG_TRACE(...) ((void)0)
#endif

#if FMT_LOG_ACTIVE_LEVEL <= FMT_LOG_LEVEL_DEBUG
#define FMT_LOG_DEBUG(...) FMT_LOG_CALL(fmtlog::Level::Debug, __VA_ARGS__)
#else
#define FMT_LOG_DEBUG(...) ((void)0)
#endif

#if FMT_LOG_ACTIVE_LEVEL <= FMT_LOG_LEVEL_INFO
#define FMT_LOG_INFO(...) FMT_LOG_CALL(fmtlog::Level::Info, __VA_ARGS__)
#else
#define FMT_LOG_INFO(...) ((void)0)
#endif

#if FMT_LOG_ACTIVE_LEVEL <= FMT_LOG_LEVEL_WARN
#define FMT_LOG_WARN(...) FMT_LOG_CALL(fmtlog::Level::Warn, __VA_ARGS__)
#else
#define FMT_LOG_WARN(...) ((void)0)
#endif

#if FMT_LOG_ACTIVE_LEVEL <= FMT_LOG_LEVEL_ERROR
#define FMT_LOG_ERROR(...) FMT_LOG_CALL(fmtlog::Level::Error, __VA_ARGS__)
#else
#define FMT_LOG_ERROR(...) ((void)0)
#endif

#if FMT_LOG_ACTIVE_LEVEL <= FMT_LOG_LEVEL_CRITICAL
#define FMT_LOG_CRITICAL(...) FMT_LOG_CALL(fmtlog::Level::Critical, __VA_ARGS__)
#else
#define FMT_LOG_CRITICAL(...) ((void)0)
#endif

#if FMT_LOG_PRINT_ENABLE
#define FMT_LOG_PRINT(...) FMT_LOG_LOGGER.print(__VA_ARGS__)
#define FMT_LOG_PRINTLN(...) FMT_LOG_LOGGER.println(__VA_ARGS__)
#else
#define FMT_LOG_PRINT(...) ((void)0)
#define FMT_LOG_PRINTLN(...) ((void)0)
#endif

/**--------------------------------------------------------------------------------------
 * Default-logger control macros
 *-------------------------------------------------------------------------------------*/

#if FMT_LOG_ACTIVE_LEVEL < FMT_LOG_LEVEL_OFF || FMT_LOG_PRINT_ENABLE

#define FMT_LOG_ADD_SINK(sink) FMT_LOG_LOGGER.addSink(sink)
#define FMT_LOG_REMOVE_SINK(sink) FMT_LOG_LOGGER.removeSink(sink)
#define FMT_LOG_SET_LEVEL(level) FMT_LOG_LOGGER.setLevel(level)
#define FMT_LOG_GET_LEVEL() FMT_LOG_LOGGER.getLevel()
#define FMT_LOG_SET_FLUSH_LEVEL(level) FMT_LOG_LOGGER.setFlushLevel(level)
#define FMT_LOG_GET_FLUSH_LEVEL() FMT_LOG_LOGGER.getFlushLevel()
#define FMT_LOG_FLUSH() FMT_LOG_LOGGER.flush()

#if defined(ARDUINO)
#define FMT_LOG_ADD_SERIAL_SINK(serial) FMT_LOG_ADD_SINK((fmtlog::serialSink<decltype(serial), serial>()))
#define FMT_LOG_REMOVE_SERIAL_SINK(serial) FMT_LOG_REMOVE_SINK((fmtlog::serialSink<decltype(serial), serial>()))
#endif

#else

#define FMT_LOG_ADD_SINK(sink) ((void)0, false)
#define FMT_LOG_REMOVE_SINK(sink) ((void)0, false)
#define FMT_LOG_SET_LEVEL(level) ((void)0)
#define FMT_LOG_GET_LEVEL() ((void)0, fmtlog::Level::Off)
#define FMT_LOG_SET_FLUSH_LEVEL(level) ((void)0)
#define FMT_LOG_GET_FLUSH_LEVEL() ((void)0, fmtlog::Level::Off)
#define FMT_LOG_FLUSH() ((void)0)

#if defined(ARDUINO)
#define FMT_LOG_ADD_SERIAL_SINK(serial) ((void)0, false)
#define FMT_LOG_REMOVE_SERIAL_SINK(serial) ((void)0, false)
#endif

#endif

/**--------------------------------------------------------------------------------------
 * Optional short LOG_* aliases (opt out with FMT_LOG_SHORT_MACROS 0)
 *-------------------------------------------------------------------------------------*/

#if FMT_LOG_SHORT_MACROS

#define LOG_TRACE(...) FMT_LOG_TRACE(__VA_ARGS__)
#define LOG_DEBUG(...) FMT_LOG_DEBUG(__VA_ARGS__)
#define LOG_INFO(...) FMT_LOG_INFO(__VA_ARGS__)
#define LOG_WARN(...) FMT_LOG_WARN(__VA_ARGS__)
#define LOG_ERROR(...) FMT_LOG_ERROR(__VA_ARGS__)
#define LOG_CRITICAL(...) FMT_LOG_CRITICAL(__VA_ARGS__)

#define LOG_PRINT(...) FMT_LOG_PRINT(__VA_ARGS__)
#define LOG_PRINTLN(...) FMT_LOG_PRINTLN(__VA_ARGS__)

#define LOG_ADD_SINK(sink) FMT_LOG_ADD_SINK(sink)
#define LOG_REMOVE_SINK(sink) FMT_LOG_REMOVE_SINK(sink)
#define LOG_SET_LEVEL(level) FMT_LOG_SET_LEVEL(level)
#define LOG_GET_LEVEL() FMT_LOG_GET_LEVEL()
#define LOG_SET_FLUSH_LEVEL(level) FMT_LOG_SET_FLUSH_LEVEL(level)
#define LOG_GET_FLUSH_LEVEL() FMT_LOG_GET_FLUSH_LEVEL()
#define LOG_FLUSH() FMT_LOG_FLUSH()

#if defined(ARDUINO)
#define LOG_ADD_SERIAL_SINK(serial) FMT_LOG_ADD_SERIAL_SINK(serial)
#define LOG_REMOVE_SERIAL_SINK(serial) FMT_LOG_REMOVE_SERIAL_SINK(serial)
#endif

#endif // FMT_LOG_SHORT_MACROS
