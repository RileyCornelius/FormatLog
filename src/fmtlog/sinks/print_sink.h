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
        class PrintSink : public BaseSink<Mutex>
        {
        public:
            explicit PrintSink(Print &out, const Formatter &formatter = defaultFormatter());

        protected:
            void writeImpl(string_view_t data) override;
            void flushImpl() override;

        private:
            Print &_out;
        };
    } // namespace detail

    using PrintSink = detail::PrintSink<DefaultMutex>;
    using PrintSinkSt = detail::PrintSink<NullMutex>;
#if FMT_LOG_HAS_FREERTOS
    using PrintSinkMt = detail::PrintSink<FreeRtosMutex>;
#endif

    template <typename Mutex>
    using PrintSinkWith = detail::PrintSink<Mutex>;

} // namespace fmtlog
