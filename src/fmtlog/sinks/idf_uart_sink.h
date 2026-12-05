#pragma once

#if defined(ESP_PLATFORM)

#include "driver/uart.h"
#include "../sink.h"

namespace fmtlog
{
    namespace detail
    {
        // Writes lines through the ESP-IDF UART driver. Works with or without Arduino.
        // The UART driver must already be installed on port before logging.
        template <typename Mutex>
        class IdfUartSink : public BaseSink<Mutex>
        {
        public:
            explicit IdfUartSink(uart_port_t port, const Formatter &formatter = defaultFormatter());

        protected:
            void writeImpl(string_view_t data) override;
            void flushImpl() override;

        private:
            uart_port_t _port;
        };
    } // namespace detail

    using IdfUartSink = detail::IdfUartSink<DefaultMutex>;
    using IdfUartSinkSt = detail::IdfUartSink<NullMutex>;
#if FMT_LOG_HAS_FREERTOS
    using IdfUartSinkMt = detail::IdfUartSink<FreeRtosMutex>;
#endif

    template <typename Mutex>
    using IdfUartSinkWith = detail::IdfUartSink<Mutex>;

} // namespace fmtlog

#endif // ESP_PLATFORM
