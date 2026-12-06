#pragma once

#include <Arduino.h>
#include "../sink.h"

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

        protected:
            void writeImpl(string_view_t data) override;
            void flushImpl() override;

        private:
            Print &_out;
        };
    } // namespace detail

    template <typename Mutex>
    detail::PrintSink<Mutex>::PrintSink(Print &out, const Formatter &formatter) : MutexSink<Mutex>(formatter), _out(out) {}

    template <typename Mutex>
    void detail::PrintSink<Mutex>::writeImpl(string_view_t data)
    {
        _out.write(reinterpret_cast<const uint8_t *>(data.data()), data.size());
    }

    template <typename Mutex>
    void detail::PrintSink<Mutex>::flushImpl()
    {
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
