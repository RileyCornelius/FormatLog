#pragma once

namespace fmtlog
{
    struct NullMutex
    {
        void lock() {}
        void unlock() {}
    };
}
