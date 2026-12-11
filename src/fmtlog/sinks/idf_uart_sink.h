#pragma once

#if defined(ESP_PLATFORM)

#include <mutex>
#include "driver/uart.h"
#include "mutex_sink.h"

// Upper bound in milliseconds that flush() waits for the UART TX FIFO to drain.
#ifndef FMT_LOG_UART_FLUSH_TIMEOUT_MS
#define FMT_LOG_UART_FLUSH_TIMEOUT_MS 100
#endif

namespace fmtlog
{
    namespace detail
    {
        // Writes lines through the ESP-IDF UART driver. Works with or without Arduino.
        // The UART driver must already be installed on port before logging.
        template <typename Mutex>
        class IdfUartSink : public MutexSink<Mutex>
        {
        public:
            explicit IdfUartSink(uart_port_t port, const Formatter &formatter = defaultFormatter());
            IdfUartSink(uart_port_t port, const Formatter &&) = delete;

            void write(string_view_t data) override;
            void flush() override;

        private:
            using MutexSink<Mutex>::_mutex;

            uart_port_t _port;
        };
    } // namespace detail

    template <typename Mutex>
    detail::IdfUartSink<Mutex>::IdfUartSink(uart_port_t port, const Formatter &formatter) : MutexSink<Mutex>(formatter), _port(port) {}

    template <typename Mutex>
    void detail::IdfUartSink<Mutex>::write(string_view_t data)
    {
        std::lock_guard<Mutex> lock(_mutex);
        uart_write_bytes(_port, data.data(), data.size());
    }

    template <typename Mutex>
    void detail::IdfUartSink<Mutex>::flush()
    {
        std::lock_guard<Mutex> lock(_mutex);
        uart_wait_tx_done(_port, pdMS_TO_TICKS(FMT_LOG_UART_FLUSH_TIMEOUT_MS));
    }

    using IdfUartSink = detail::IdfUartSink<DefaultMutex>;
    using IdfUartSinkSt = detail::IdfUartSink<NullMutex>;
#if FMT_LOG_HAS_FREERTOS
    using IdfUartSinkMt = detail::IdfUartSink<FreeRtosMutex>;
#endif

    template <typename Mutex>
    using IdfUartSinkWith = detail::IdfUartSink<Mutex>;

} // namespace fmtlog

#endif // ESP_PLATFORM
