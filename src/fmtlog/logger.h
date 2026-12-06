#pragma once

#include <array>
#include <stddef.h>
#include <utility>
#include "common.h"
#include "level.h"
#include "log_message.h"
#include "sink.h"

namespace fmtlog
{
    class Logger
    {
    public:
        Logger()
            : _sinks(),
              _sinkCount(0),
              _level(static_cast<Level>(FMT_LOG_LEVEL)),
              _flushLevel(static_cast<Level>(FMT_LOG_FLUSH_LEVEL))
        {
        }

        Logger(const Logger &) = delete;
        Logger &operator=(const Logger &) = delete;

        bool addSink(Sink & sink);
        bool removeSink(Sink & sink);

        void setLevel(Level level) { _level = level; }
        Level level() const { return _level; }
        bool shouldLog(Level level) const { return level != Level::Off && level >= _level; }

        void setFlushLevel(Level level) { _flushLevel = level; }
        Level flushLevel() const { return _flushLevel; }

        void flush();

        template <typename... Args>
        void log(const SourceLocation &source, Level level, format_string_t<Args...> format, Args &&...args)
        {
            if (!shouldLog(level))
            {
                return;
            }
            vLog(source, level, format.get(), fmtlog::make_format_args(args...));
        }

        template <typename... Args>
        void log(Level level, format_string_t<Args...> format, Args && ...args)
        {
            log(SourceLocation(), level, format, std::forward<Args>(args)...);
        }

        template <typename T>
        void log(Level level, const T &value)
        {
            log(SourceLocation(), level, value);
        }

        template <typename T>
        void log(const SourceLocation &source, Level level, const T &value)
        {
            log(source, level, "{}", value);
        }

        void log(const SourceLocation &source, Level level, string_view_t message);

        void log(Level level, string_view_t message)
        {
            log(SourceLocation(), level, message);
        }

        template <typename... Args>
        void trace(format_string_t<Args...> format, Args && ...args)
        {
            log(Level::Trace, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void debug(format_string_t<Args...> format, Args && ...args)
        {
            log(Level::Debug, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void info(format_string_t<Args...> format, Args && ...args)
        {
            log(Level::Info, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void warn(format_string_t<Args...> format, Args && ...args)
        {
            log(Level::Warn, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void error(format_string_t<Args...> format, Args && ...args)
        {
            log(Level::Error, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void critical(format_string_t<Args...> format, Args && ...args)
        {
            log(Level::Critical, format, std::forward<Args>(args)...);
        }

        template <typename T>
        void trace(const T &value)
        {
            log(Level::Trace, value);
        }

        template <typename T>
        void debug(const T &value)
        {
            log(Level::Debug, value);
        }

        template <typename T>
        void info(const T &value)
        {
            log(Level::Info, value);
        }

        template <typename T>
        void warn(const T &value)
        {
            log(Level::Warn, value);
        }

        template <typename T>
        void error(const T &value)
        {
            log(Level::Error, value);
        }

        template <typename T>
        void critical(const T &value)
        {
            log(Level::Critical, value);
        }

        template <typename... Args>
        void print(format_string_t<Args...> format, Args && ...args)
        {
            vWrite(false, format.get(), fmtlog::make_format_args(args...));
        }

        template <typename T>
        void print(const T &value)
        {
            print("{}", value);
        }

        void println() { write(string_view_t(FMT_LOG_EOL)); }

        template <typename... Args>
        void println(format_string_t<Args...> format, Args && ...args)
        {
            vWrite(true, format.get(), fmtlog::make_format_args(args...));
        }

        template <typename T>
        void println(const T &value)
        {
            println("{}", value);
        }

    private:
        void vLog(const SourceLocation &source, Level level, string_view_t format, format_args_t args);
        void vWrite(bool newline, string_view_t format, format_args_t args);
        void write(string_view_t text);

        std::array<Sink *, FMT_LOG_MAX_SINKS> _sinks;
        size_t _sinkCount;
        Level _level;
        Level _flushLevel;
    };

    inline bool Logger::addSink(Sink &sink)
    {
        for (size_t i = 0; i < _sinkCount; ++i)
        {
            if (_sinks[i] == &sink)
            {
                return false;
            }
        }
        if (_sinkCount >= _sinks.size())
        {
            return false;
        }
        _sinks[_sinkCount++] = &sink;
        return true;
    }

    inline bool Logger::removeSink(Sink &sink)
    {
        for (size_t i = 0; i < _sinkCount; ++i)
        {
            if (_sinks[i] == &sink)
            {
                for (size_t j = i + 1; j < _sinkCount; ++j)
                {
                    _sinks[j - 1] = _sinks[j];
                }
                _sinks[--_sinkCount] = nullptr;
                return true;
            }
        }
        return false;
    }

    inline void Logger::flush()
    {
        for (size_t i = 0; i < _sinkCount; ++i)
        {
            _sinks[i]->flush();
        }
    }

    inline void Logger::log(const SourceLocation &source, Level level, string_view_t message)
    {
        if (!shouldLog(level))
        {
            return;
        }

        const LogMessage record = {level, now(), source, message};

        for (size_t i = 0; i < _sinkCount; ++i)
        {
            if (_sinks[i]->shouldLog(record.level))
            {
                _sinks[i]->log(record);
            }
        }

        if (level >= _flushLevel)
        {
            flush();
        }
    }

    inline void Logger::vLog(const SourceLocation &source, Level level, string_view_t format, format_args_t args)
    {
        memory_buf_t payload;
        fmtlog::vformat_to(payload, format, args);
        log(source, level, fmtlog::to_string_view(payload));
    }

    inline void Logger::vWrite(bool newline, string_view_t format, format_args_t args)
    {
        memory_buf_t text;
        fmtlog::vformat_to(text, format, args);
        if (newline)
        {
            fmtlog::append(text, FMT_LOG_EOL);
        }
        write(fmtlog::to_string_view(text));
    }

    inline void Logger::write(string_view_t text)
    {
        for (size_t i = 0; i < _sinkCount; ++i)
        {
            _sinks[i]->write(text);
        }
    }
}
