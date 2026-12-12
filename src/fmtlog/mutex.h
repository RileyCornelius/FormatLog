#pragma once

#include <mutex>
#include "mutexes/null_mutex.h"

#ifndef FMT_LOG_DEFAULT_MUTEX
#define FMT_LOG_DEFAULT_MUTEX fmtlog::NullMutex
#endif

// Platform checks only make adapters available. The application chooses the mutex.
#if defined(__has_include)
#if defined(ESP_PLATFORM)
#if __has_include(<freertos/FreeRTOS.h>) && __has_include(<freertos/semphr.h>)
#include "mutexes/freertos_mutex.h"
#endif
#elif defined(__FREERTOS) || defined(ARDUINO_NRF52_ADAFRUIT) || defined(INC_FREERTOS_H)
#if __has_include(<FreeRTOS.h>) && __has_include(<semphr.h>)
#include "mutexes/freertos_mutex.h"
#endif
#endif

#if defined(__ZEPHYR__) && __has_include(<zephyr/kernel.h>)
#include "mutexes/zephyr_mutex.h"
#endif

#if (defined(CMSIS_OS2_H_) || defined(RTE_CMSIS_RTOS2)) && __has_include(<cmsis_os2.h>)
#include "mutexes/cmsis_mutex.h"
#endif
#endif // __has_include

namespace fmtlog
{
    using DefaultMutex = FMT_LOG_DEFAULT_MUTEX;
}
