#pragma once

#include <mutex>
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
        explicit Sink(const Formatter &formatter = defaultFormatter())
            : _formatter(&formatter), _level(Level::Trace) {}
        Sink(const Formatter &&) = delete;
        virtual ~Sink() = default;

        Sink(const Sink &) = delete;
        Sink &operator=(const Sink &) = delete;

        virtual void log(const LogMessage &message)
        {
            memory_buf_t formatted;
            formatter().format(message, formatted);
            write(fmtlog::to_string_view(formatted));
        }

        virtual void write(string_view_t data) = 0;
        virtual void flush() = 0;

        void setLevel(Level level) { _level = level; }
        Level level() const { return _level; }
        bool shouldLog(Level level) const { return level != Level::Off && level >= _level; }

        void setFormatter(const Formatter &formatter) { _formatter = &formatter; }
        const Formatter &formatter() const { return *_formatter; }

    private:
        const Formatter *_formatter;
        Level _level;
    };

    class BasicSink : public Sink
    {
    public:
        explicit BasicSink(const Formatter &formatter = defaultFormatter()) : Sink(formatter) {}
        BasicSink(const Formatter &&) = delete;

        void write(string_view_t data) override { writeImpl(data); }
        void flush() override { flushImpl(); }

    protected:
        virtual void writeImpl(string_view_t data) = 0;
        virtual void flushImpl() {}
    };

    template <typename Mutex = DefaultMutex>
    class MutexSink : public Sink
    {
    public:
        explicit MutexSink(const Formatter &formatter = defaultFormatter()) : Sink(formatter), _mutex() {}
        MutexSink(const Formatter &&) = delete;

        void write(string_view_t data) override
        {
            std::lock_guard<Mutex> lock(_mutex);
            writeImpl(data);
        }

        void flush() override
        {
            std::lock_guard<Mutex> lock(_mutex);
            flushImpl();
        }

    protected:
        // Called under _mutex. Must not log recursively.
        virtual void writeImpl(string_view_t data) = 0;
        virtual void flushImpl() {}

        Mutex _mutex;
    };

} // namespace fmtlog
