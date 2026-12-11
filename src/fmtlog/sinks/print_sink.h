#pragma once

#include <Arduino.h>
#include <mutex>
#include "mutex_sink.h"

namespace fmtlog
{
    namespace detail
    {
        // Writes lines to any Arduino Print (Serial, Serial1, USB CDC, WiFiClient, EthernetClient).
        // out is borrowed and must outlive the sink. Call begin() on the stream yourself.
        template <typename Mutex>
        class PrintSink : public MutexSink<Mutex>
        {
        public:
            explicit PrintSink(Print &out, const Formatter &formatter = defaultFormatter());
            PrintSink(Print &out, const Formatter &&) = delete;

            void write(string_view_t data) override;
            void flush() override;

        private:
            using MutexSink<Mutex>::_mutex;

            Print &_out;
        };
    } // namespace detail

    template <typename Mutex>
    detail::PrintSink<Mutex>::PrintSink(Print &out, const Formatter &formatter) : MutexSink<Mutex>(formatter), _out(out) {}

    template <typename Mutex>
    void detail::PrintSink<Mutex>::write(string_view_t data)
    {
        std::lock_guard<Mutex> lock(_mutex);
        _out.write(reinterpret_cast<const uint8_t *>(data.data()), data.size());
    }

    template <typename Mutex>
    void detail::PrintSink<Mutex>::flush()
    {
        std::lock_guard<Mutex> lock(_mutex);
        _out.flush();
    }

    using PrintSink = detail::PrintSink<DefaultMutex>;
    using PrintSinkSt = detail::PrintSink<NullMutex>;
#if FMT_LOG_HAS_FREERTOS
    using PrintSinkMt = detail::PrintSink<FreeRtosMutex>;
#endif

    template <typename Mutex>
    using PrintSinkWith = detail::PrintSink<Mutex>;

} // namespace fmtlog
