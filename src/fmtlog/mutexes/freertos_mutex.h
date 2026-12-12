#pragma once

#include <cstdlib>
#if defined(ESP_PLATFORM)
#include <freertos/FreeRTOS.h>
#else
#include <FreeRTOS.h>
#endif

#if configUSE_MUTEXES == 1
#if defined(ESP_PLATFORM)
#include <freertos/semphr.h>
#else
#include <semphr.h>
#endif

namespace fmtlog
{
    class FreeRtosMutex
    {
    public:
        FreeRtosMutex()
#if configSUPPORT_STATIC_ALLOCATION == 1
            : _handle(xSemaphoreCreateMutexStatic(&_storage))
#else
            : _handle(xSemaphoreCreateMutex())
#endif
        {
            if (_handle == nullptr)
            {
                std::abort();
            }
        }

        ~FreeRtosMutex() { vSemaphoreDelete(_handle); }

        FreeRtosMutex(const FreeRtosMutex &) = delete;
        FreeRtosMutex &operator=(const FreeRtosMutex &) = delete;

        void lock() noexcept
        {
            if (xSemaphoreTake(_handle, portMAX_DELAY) != pdTRUE)
            {
                std::abort();
            }
        }

        void unlock() noexcept
        {
            if (xSemaphoreGive(_handle) != pdTRUE)
            {
                std::abort();
            }
        }

    private:
#if configSUPPORT_STATIC_ALLOCATION == 1
        StaticSemaphore_t _storage;
#endif
        SemaphoreHandle_t _handle;
    };
}
#endif
