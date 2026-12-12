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
    // Install the ESP-IDF UART driver on the port before logging.
    template <typename Mutex>
    class IdfUartSinkT : public MutexSink<Mutex>
    {
    public:
        explicit IdfUartSinkT(uart_port_t port, const Formatter &formatter = defaultFormatter())
            : MutexSink<Mutex>(formatter), _port(port) {}
        IdfUartSinkT(uart_port_t port, const Formatter &&) = delete;

        void write(string_view_t data) override
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            uart_write_bytes(_port, data.data(), data.size());
        }

        void flush() override
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            uart_wait_tx_done(_port, pdMS_TO_TICKS(FMT_LOG_UART_FLUSH_TIMEOUT_MS));
        }

    private:
        uart_port_t _port;
    };

    using IdfUartSink = IdfUartSinkT<DefaultMutex>;

} // namespace fmtlog

#endif // ESP_PLATFORM
