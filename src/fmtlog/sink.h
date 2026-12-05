#pragma once

#include <mutex>
#include "common.h"
#include "formatter.h"
#include "level.h"
#include "log_message.h"
#include "mutex.h"

namespace fmtlog
{
    /**----------------------------------------------------------------------------------
     * Sink (seam)
     *
     * Non-templated interface borrowed by Logger. Future structured sinks can inherit
     * Sink directly; text transport sinks inherit BaseSink<Mutex> and implement only
     * writeImpl() and optional flushImpl().
     *
     * Ownership: the caller owns every Sink and keeps it alive while attached.
     *---------------------------------------------------------------------------------*/
    class Sink
    {
    public:
        explicit Sink(const Formatter &formatter = defaultFormatter());
        virtual ~Sink() = default;

        Sink(const Sink &) = delete;
        Sink &operator=(const Sink &) = delete;

        virtual void log(const LogMessage &message) = 0;
        virtual void write(string_view_t data) = 0;
        virtual void flush() = 0;

        void setLevel(Level level);
        Level level() const;
        // Returns true when level != Level::Off && level >= _level.
        bool shouldLog(Level level) const;

        // Setup-time only; not synchronized with concurrent log() calls.
        void setFormatter(const Formatter &formatter);
        const Formatter &formatter() const;

    private:
        const Formatter *_formatter;
        Level _level;
    };

    /**----------------------------------------------------------------------------------
     * BaseSink<Mutex>
     *
     * Implements level filtering, formatting into a stack memory_buf_t, and locking via
     * std::lock_guard<Mutex>. Subclasses override writeImpl() and optionally flushImpl().
     *---------------------------------------------------------------------------------*/
    template <typename Mutex = DefaultMutex>
    class BaseSink : public Sink
    {
    public:
        explicit BaseSink(const Formatter &formatter = defaultFormatter());

        void log(const LogMessage &message) override;
        void write(string_view_t data) override;
        void flush() override;

    protected:
        // Called under _mutex. Must not log recursively.
        virtual void writeImpl(string_view_t data) = 0;
        virtual void flushImpl() {}

        Mutex _mutex;
    };

} // namespace fmtlog
