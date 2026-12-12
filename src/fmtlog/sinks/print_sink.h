#pragma once

#include <Arduino.h>
#include <mutex>
#include "mutex_sink.h"

namespace fmtlog
{
    // The caller initializes the Arduino Print object and keeps it alive for the sink.
    template <typename Mutex>
    class PrintSinkT : public MutexSink<Mutex>
    {
    public:
        explicit PrintSinkT(Print &output, const Formatter &formatter = defaultFormatter())
            : MutexSink<Mutex>(formatter), _output(output) {}
        PrintSinkT(Print &output, const Formatter &&) = delete;

        void write(string_view_t data) override
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            _output.write(reinterpret_cast<const uint8_t *>(data.data()), data.size());
        }

        void flush() override
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            _output.flush();
        }

    private:
        Print &_output;
    };

    using PrintSink = PrintSinkT<DefaultMutex>;

} // namespace fmtlog
