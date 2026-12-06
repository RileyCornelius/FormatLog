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
        Sink(const Formatter &&) = delete;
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
        void setFormatter(const Formatter &&) = delete;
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
        BaseSink(const Formatter &&) = delete;

        void log(const LogMessage &message) override;
        void write(string_view_t data) override;
        void flush() override;

    protected:
        // Called under _mutex. Must not log recursively.
        virtual void writeImpl(string_view_t data) = 0;
        virtual void flushImpl() {}

        Mutex _mutex;
    };

    inline Sink::Sink(const Formatter &formatter) : _formatter(&formatter), _level(Level::Trace) {}

    inline void Sink::setLevel(Level level)
    {
        _level = level;
    }

    inline Level Sink::level() const
    {
        return _level;
    }

    inline bool Sink::shouldLog(Level level) const
    {
        return level != Level::Off && level >= _level;
    }

    inline void Sink::setFormatter(const Formatter &formatter)
    {
        _formatter = &formatter;
    }

    inline const Formatter &Sink::formatter() const
    {
        return *_formatter;
    }

    template <typename Mutex>
    BaseSink<Mutex>::BaseSink(const Formatter &formatter) : Sink(formatter), _mutex() {}

    template <typename Mutex>
    void BaseSink<Mutex>::log(const LogMessage &message)
    {
        if (!shouldLog(message.level))
        {
            return;
        }

        memory_buf_t formatted;
        formatter().format(message, formatted);

        std::lock_guard<Mutex> lock(_mutex);
        writeImpl(fmtlog::to_string_view(formatted));
    }

    template <typename Mutex>
    void BaseSink<Mutex>::write(string_view_t data)
    {
        std::lock_guard<Mutex> lock(_mutex);
        writeImpl(data);
    }

    template <typename Mutex>
    void BaseSink<Mutex>::flush()
    {
        std::lock_guard<Mutex> lock(_mutex);
        flushImpl();
    }

} // namespace fmtlog
