#pragma once

#include "../common.h"
#include "../level.h"
#include "../log_message.h"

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

} // namespace fmtlog
