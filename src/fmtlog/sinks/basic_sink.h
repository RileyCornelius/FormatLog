#pragma once

#include "../common.h"
#include "../formatter.h"
#include "../level.h"
#include "../log_message.h"
#include "sink.h"

namespace fmtlog
{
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
        void setFormatter(const Formatter &&) = delete;
        const Formatter &formatter() const { return *_formatter; }

    private:
        const Formatter *_formatter;
        Level _level;
    };

} // namespace fmtlog
