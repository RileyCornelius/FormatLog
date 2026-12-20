#pragma once

#include <array>
#include <stddef.h>
#include <utility>
#include "common.h"
#include "level.h"
#include "log_message.h"
#include "sinks/sink.h"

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

        void setLevel(Level level) { _level = level; }
        Level getLevel() const { return _level; }
        bool shouldLog(Level level) const { return level != Level::Off && level >= _level; }

        void setFlushLevel(Level level) { _flushLevel = level; }
        Level getFlushLevel() const { return _flushLevel; }
        bool shouldFlush(Level level) const { return level != Level::Off && level >= _flushLevel; }

        void flush() { flush_(); }

        bool addSink(Sink &sink)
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

        bool removeSink(Sink &sink)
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

        template <typename... Args>
        void log(const SourceLocation &source, Level level, format_string_t<Args...> format, Args &&...args)
        {
            log_(source, level, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void log(Level level, format_string_t<Args...> format, Args &&...args)
        {
            log_(SourceLocation(), level, format, std::forward<Args>(args)...);
        }

        template <typename T, enable_if_not_text_t<T> = 0>
        void log(Level level, const T &value)
        {
            log(SourceLocation(), level, value);
        }

        template <typename T, enable_if_not_text_t<T> = 0>
        void log(const SourceLocation &source, Level level, const T &value)
        {
            log_(source, level, "{}", value);
        }

        void log(const SourceLocation &source, Level level, string_view_t message)
        {
            if (!shouldLog(level))
            {
                return;
            }
            const LogMessage record = {level, now(), source, message};
            sink_(record);
        }

        void log(Level level, string_view_t message)
        {
            log(SourceLocation(), level, message);
        }

        template <typename... Args>
        void trace(format_string_t<Args...> format, Args &&...args)
        {
            log(Level::Trace, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void debug(format_string_t<Args...> format, Args &&...args)
        {
            log(Level::Debug, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void info(format_string_t<Args...> format, Args &&...args)
        {
            log(Level::Info, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void warn(format_string_t<Args...> format, Args &&...args)
        {
            log(Level::Warn, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void error(format_string_t<Args...> format, Args &&...args)
        {
            log(Level::Error, format, std::forward<Args>(args)...);
        }

        template <typename... Args>
        void critical(format_string_t<Args...> format, Args &&...args)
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
        void print(format_string_t<Args...> format, Args &&...args)
        {
            auto store = fmtlog::make_format_args(args...);
            writeFormat_(false, format.get(), store);
        }

        template <typename T, enable_if_not_text_t<T> = 0>
        void print(const T &value)
        {
            print("{}", value);
        }

        void print(string_view_t text) { write_(text); }

        void println() { write_(string_view_t(FMT_LOG_EOL)); }

        template <typename... Args>
        void println(format_string_t<Args...> format, Args &&...args)
        {
            auto store = fmtlog::make_format_args(args...);
            writeFormat_(true, format.get(), store);
        }

        template <typename T, enable_if_not_text_t<T> = 0>
        void println(const T &value)
        {
            println("{}", value);
        }

        void println(string_view_t text)
        {
            memory_buf_t line;
            fmtlog::append(line, text);
            fmtlog::append(line, FMT_LOG_EOL);
            write_(fmtlog::to_string_view(line));
        }

    protected:
        template <typename... Args>
        void log_(const SourceLocation &source, Level level, format_string_t<Args...> format, Args &&...args)
        {
            if (!shouldLog(level))
            {
                return;
            }
            auto store = fmtlog::make_format_args(args...);
            logFormat_(source, level, format.get(), store);
        }

        void logFormat_(const SourceLocation &source, Level level, string_view_t format, format_args_t args)
        {
            memory_buf_t payload;
            fmtlog::vformat_to(payload, format, args);
            const LogMessage record = {level, now(), source, fmtlog::to_string_view(payload)};
            sink_(record);
        }

        void writeFormat_(bool newline, string_view_t format, format_args_t args)
        {
            memory_buf_t text;
            fmtlog::vformat_to(text, format, args);
            if (newline)
            {
                fmtlog::append(text, FMT_LOG_EOL);
            }
            write_(fmtlog::to_string_view(text));
        }

        void sink_(const LogMessage &record)
        {
            for (size_t i = 0; i < _sinkCount; ++i)
            {
                if (_sinks[i]->shouldLog(record.level))
                {
                    _sinks[i]->log(record);
                }
            }

            if (shouldFlush(record.level))
            {
                flush_();
            }
        }

        void write_(string_view_t text)
        {
            for (size_t i = 0; i < _sinkCount; ++i)
            {
                _sinks[i]->write(text);
            }
        }

        void flush_()
        {
            for (size_t i = 0; i < _sinkCount; ++i)
            {
                _sinks[i]->flush();
            }
        }

    private:
        std::array<Sink *, FMT_LOG_MAX_SINKS> _sinks;
        size_t _sinkCount;
        Level _level;
        Level _flushLevel;
    };
}
