#pragma once

/**--------------------------------------------------------------------------------------
 * Mutex policy
 *
 * MutexSink<Mutex> locks via std::lock_guard<Mutex>, which requires only lock() and
 * unlock(). FreeRTOS is auto-detected and selected as DefaultMutex when available;
 * otherwise NullMutex is used. Override with -D FMT_LOG_MUTEX=YourMutex.
 *-------------------------------------------------------------------------------------*/

#include <mutex>

#if defined(ESP_PLATFORM)
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#define FMT_LOG_HAS_FREERTOS 1
#elif defined(ARDUINO_ARCH_RP2040) && !defined(__FREERTOS)
// arduino-pico always ships a FreeRTOS.h that #errors unless __FREERTOS is defined.
#elif defined(__has_include)
#if __has_include(<FreeRTOS.h>) && __has_include(<semphr.h>)
#include <FreeRTOS.h>
#include <semphr.h>
#define FMT_LOG_HAS_FREERTOS 1
#endif
#endif

#ifndef FMT_LOG_HAS_FREERTOS
#define FMT_LOG_HAS_FREERTOS 0
#endif

namespace fmtlog
{
    struct NullMutex
    {
        void lock() {}
        void unlock() {}
    };

#if FMT_LOG_HAS_FREERTOS
    // FreeRTOS mutex compatible with std::lock_guard. Uses static allocation when
    // configSUPPORT_STATIC_ALLOCATION is enabled and falls back to dynamic allocation
    // otherwise. Not safe to call from an ISR.
    class FreeRtosMutex
    {
    public:
        FreeRtosMutex();
        ~FreeRtosMutex();

        FreeRtosMutex(const FreeRtosMutex &) = delete;
        FreeRtosMutex &operator=(const FreeRtosMutex &) = delete;

        void lock();
        void unlock();

    private:
#if defined(configSUPPORT_STATIC_ALLOCATION) && configSUPPORT_STATIC_ALLOCATION
        StaticSemaphore_t _storage;
#endif
        SemaphoreHandle_t _handle;
    };

#if defined(configSUPPORT_STATIC_ALLOCATION) && configSUPPORT_STATIC_ALLOCATION
    inline FreeRtosMutex::FreeRtosMutex() : _handle(xSemaphoreCreateMutexStatic(&_storage)) {}
#else
    inline FreeRtosMutex::FreeRtosMutex() : _handle(xSemaphoreCreateMutex()) {}
#endif

    inline FreeRtosMutex::~FreeRtosMutex()
    {
        if (_handle != nullptr)
        {
            vSemaphoreDelete(_handle);
        }
    }

    inline void FreeRtosMutex::lock()
    {
        xSemaphoreTake(_handle, portMAX_DELAY);
    }

    inline void FreeRtosMutex::unlock()
    {
        xSemaphoreGive(_handle);
    }
#endif

#ifndef FMT_LOG_MUTEX
#if FMT_LOG_HAS_FREERTOS
#define FMT_LOG_MUTEX fmtlog::FreeRtosMutex
#else
#define FMT_LOG_MUTEX fmtlog::NullMutex
#endif
#endif

    using DefaultMutex = FMT_LOG_MUTEX;

} // namespace fmtlog
