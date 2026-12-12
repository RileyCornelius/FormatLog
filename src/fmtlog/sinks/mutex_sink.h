#pragma once

#include "../formatter.h"
#include "../mutex.h"
#include "basic_sink.h"

namespace fmtlog
{
    template <typename Mutex = DefaultMutex>
    class MutexSink : public BasicSink
    {
    public:
        explicit MutexSink(const Formatter &formatter = defaultFormatter())
            : BasicSink(formatter), _mutex() {}
        MutexSink(const Formatter &&) = delete;

    protected:
        mutable Mutex _mutex;
    };

} // namespace fmtlog
