#pragma once

#include <Arduino.h>
#include <mutex>
#include "mutex_sink.h"

namespace fmtlog
{
    namespace internal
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
    } // namespace internal

    template <typename Mutex>
    internal::PrintSink<Mutex>::PrintSink(Print &out, const Formatter &formatter) : MutexSink<Mutex>(formatter), _out(out) {}

    template <typename Mutex>
    void internal::PrintSink<Mutex>::write(string_view_t data)
    {
        std::lock_guard<Mutex> lock(_mutex);
        _out.write(reinterpret_cast<const uint8_t *>(data.data()), data.size());
    }

    template <typename Mutex>
    void internal::PrintSink<Mutex>::flush()
    {
        std::lock_guard<Mutex> lock(_mutex);
        _out.flush();
    }

    using PrintSink = internal::PrintSink<DefaultMutex>;

} // namespace fmtlog
