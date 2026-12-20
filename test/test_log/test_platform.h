#pragma once

#if defined(ARDUINO)
#include <Arduino.h>
#else
#define FMT_LOG_NOW() 1234u
#endif
