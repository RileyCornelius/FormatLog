#pragma once

#include <cstdlib>
#include <zephyr/kernel.h>

namespace fmtlog
{
    class ZephyrMutex
    {
    public:
        ZephyrMutex()
        {
            if (k_mutex_init(&_mutex) != 0)
            {
                std::abort();
            }
        }

        ZephyrMutex(const ZephyrMutex &) = delete;
        ZephyrMutex &operator=(const ZephyrMutex &) = delete;

        void lock() noexcept
        {
            if (k_mutex_lock(&_mutex, K_FOREVER) != 0)
            {
                std::abort();
            }
        }

        void unlock() noexcept
        {
            if (k_mutex_unlock(&_mutex) != 0)
            {
                std::abort();
            }
        }

    private:
        struct k_mutex _mutex;
    };
}
