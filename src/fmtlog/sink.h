#pragma once

#include "common.h"
#include "formatter.h"
#include "level.h"
#include "log_message.h"
#include "mutex.h"

namespace fmtlog
{
    class Sink
    {
    public:
        virtual ~Sink() = default;

        Sink(const Sink &) = delete;
        Sink &operator=(const Sink &) = delete;

        virtual void log(const LogMessage &message) = 0;
        virtual void write(string_view_t data) = 0;
        virtual void flush() = 0;

        virtual void setLevel(Level level) = 0;
        virtual Level level() const = 0;
        virtual bool shouldLog(Level level) const = 0;

    protected:
        Sink() = default;
    };

    class BasicSink : public Sink
    {
    public:
        explicit BasicSink(const Formatter &formatter = defaultFormatter())
            : _formatter(&formatter), _level(Level::Trace) {}
        BasicSink(const Formatter &&) = delete;

        void log(const LogMessage &message) override
        {
            memory_buf_t formatted;
            formatter().format(message, formatted);
            write(fmtlog::to_string_view(formatted));
        }

        void flush() override {}

        void setLevel(Level level) override { _level = level; }
        Level level() const override { return _level; }
        bool shouldLog(Level level) const override { return level != Level::Off && level >= _level; }

        void setFormatter(const Formatter &formatter) { _formatter = &formatter; }
        const Formatter &formatter() const { return *_formatter; }

    private:
        const Formatter *_formatter;
        Level _level;
    };

    template <typename Mutex = DefaultMutex>
    class MutexSink : public BasicSink
    {
    public:
        explicit MutexSink(const Formatter &formatter = defaultFormatter())
            : BasicSink(formatter), _mutex() {}
        MutexSink(const Formatter &&) = delete;

    protected:
        Mutex _mutex;
    };

} // namespace fmtlog
