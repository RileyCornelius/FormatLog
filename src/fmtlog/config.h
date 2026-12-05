#pragma once

#if __cplusplus < 201103L && (!defined(_MSC_VER) || _MSC_VER < 1910)
#error "FormatLog requires C++11 or newer. Configure your compiler for C++11."
#endif

/**--------------------------------------------------------------------------------------
 * Compile-time configuration
 *
 * Every macro below is a default. Runtime state lives in PreambleOptions, Sink, and
 * Logger; these macros seed initial values.
 *
 * Set these consistently across every translation unit, either via build_flags or in a
 * shared project header (e.g. log.h) included before FormatLog.h everywhere.
 *-------------------------------------------------------------------------------------*/

#define FMT_LOG_VERSION_MAJOR 2
#define FMT_LOG_VERSION_MINOR 0
#define FMT_LOG_VERSION_PATCH 0

/**--------------------------------------------------------------------------------------
 * Option values (plain integers for preprocessor comparison)
 *-------------------------------------------------------------------------------------*/

// Lower value means more verbose. Matches fmtlog::Level.
#define FMT_LOG_LEVEL_TRACE 0
#define FMT_LOG_LEVEL_DEBUG 1
#define FMT_LOG_LEVEL_INFO 2
#define FMT_LOG_LEVEL_WARN 3
#define FMT_LOG_LEVEL_ERROR 4
#define FMT_LOG_LEVEL_CRITICAL 5
#define FMT_LOG_LEVEL_OFF 6

// Matches fmtlog::TimeFormat
#define FMT_LOG_TIME_NONE 0
#define FMT_LOG_TIME_MILLIS 1
#define FMT_LOG_TIME_MICROS 2

// Matches fmtlog::LevelText
#define FMT_LOG_LEVEL_TEXT_NONE 0
#define FMT_LOG_LEVEL_TEXT_LETTER 1
#define FMT_LOG_LEVEL_TEXT_SHORT 2
#define FMT_LOG_LEVEL_TEXT_FULL 3

// Matches fmtlog::SourceFormat
#define FMT_LOG_SOURCE_NONE 0
#define FMT_LOG_SOURCE_FILE 1
#define FMT_LOG_SOURCE_FILE_LINE 2
#define FMT_LOG_SOURCE_FILE_LINE_FUNCTION 3

/**--------------------------------------------------------------------------------------
 * Filtering
 *-------------------------------------------------------------------------------------*/

// Compile-time strip: call macros below this level expand to ((void)0).
#ifndef FMT_LOG_ACTIVE_LEVEL
#define FMT_LOG_ACTIVE_LEVEL FMT_LOG_LEVEL_TRACE
#endif

// Runtime: initial Logger level.
#ifndef FMT_LOG_LEVEL
#define FMT_LOG_LEVEL FMT_LOG_LEVEL_TRACE
#endif

// Runtime: initial Logger flush level. Messages at or above it flush every sink.
#ifndef FMT_LOG_FLUSH_LEVEL
#define FMT_LOG_FLUSH_LEVEL FMT_LOG_LEVEL_OFF
#endif

// Compile-time toggle for FMT_LOG_PRINT / FMT_LOG_PRINTLN (independent of log level).
#ifndef FMT_LOG_PRINT_ENABLE
#define FMT_LOG_PRINT_ENABLE 1
#endif

/**--------------------------------------------------------------------------------------
 * Memory
 *-------------------------------------------------------------------------------------*/

// Stack bytes per memory_buf_t. Longer output spills to the heap and is never truncated.
#ifndef FMT_LOG_BUFFER_SIZE
#define FMT_LOG_BUFFER_SIZE 128
#endif

// Maximum sinks attached to one Logger.
#ifndef FMT_LOG_MAX_SINKS
#define FMT_LOG_MAX_SINKS 4
#endif

/**--------------------------------------------------------------------------------------
 * Preamble defaults (seed PreambleOptions member initializers)
 *-------------------------------------------------------------------------------------*/

#ifndef FMT_LOG_PREAMBLE_TIME
#define FMT_LOG_PREAMBLE_TIME FMT_LOG_TIME_NONE
#endif

#ifndef FMT_LOG_PREAMBLE_LEVEL
#define FMT_LOG_PREAMBLE_LEVEL FMT_LOG_LEVEL_TEXT_SHORT
#endif

#ifndef FMT_LOG_PREAMBLE_SOURCE
#define FMT_LOG_PREAMBLE_SOURCE FMT_LOG_SOURCE_FILE_LINE
#endif

#ifndef FMT_LOG_COLOR
#define FMT_LOG_COLOR 0
#endif

// Global line ending appended by formatters and println.
#ifndef FMT_LOG_EOL
#define FMT_LOG_EOL "\r\n"
#endif

// 0 passes an empty SourceLocation from call macros to save flash strings.
#ifndef FMT_LOG_SOURCE_LOCATION
#define FMT_LOG_SOURCE_LOCATION 1
#endif

/**--------------------------------------------------------------------------------------
 * Macros and default logger
 *-------------------------------------------------------------------------------------*/

// Pure compile-time toggle: 1 defines LOG_* aliases alongside FMT_LOG_* macros.
// Set to 0 before including FormatLog.h to opt out of LOG_* aliases.
#ifndef FMT_LOG_SHORT_MACROS
#define FMT_LOG_SHORT_MACROS 1
#endif

// Mutex policy for sinks is selected in fmtlog/mutex.h:
// defaults to FreeRtosMutex when FreeRTOS is detected, otherwise NullMutex.
// Override via build_flags: -D FMT_LOG_MUTEX=fmtlog::NullMutex

// 1 attaches a library-owned PrintSink on FMT_LOG_SERIAL to defaultLogger() under Arduino.
#ifndef FMT_LOG_DEFAULT_SINK
#if defined(ARDUINO)
#define FMT_LOG_DEFAULT_SINK 1
#else
#define FMT_LOG_DEFAULT_SINK 0
#endif
#endif

#ifndef FMT_LOG_SERIAL
#define FMT_LOG_SERIAL Serial
#endif

/**--------------------------------------------------------------------------------------
 * Validation
 *-------------------------------------------------------------------------------------*/

static_assert(FMT_LOG_ACTIVE_LEVEL >= FMT_LOG_LEVEL_TRACE && FMT_LOG_ACTIVE_LEVEL <= FMT_LOG_LEVEL_OFF,
              "FMT_LOG_ACTIVE_LEVEL must be one of FMT_LOG_LEVEL_*");
static_assert(FMT_LOG_LEVEL >= FMT_LOG_LEVEL_TRACE && FMT_LOG_LEVEL <= FMT_LOG_LEVEL_OFF,
              "FMT_LOG_LEVEL must be one of FMT_LOG_LEVEL_*");
static_assert(FMT_LOG_FLUSH_LEVEL >= FMT_LOG_LEVEL_TRACE && FMT_LOG_FLUSH_LEVEL <= FMT_LOG_LEVEL_OFF,
              "FMT_LOG_FLUSH_LEVEL must be one of FMT_LOG_LEVEL_*");
static_assert(FMT_LOG_PREAMBLE_TIME >= FMT_LOG_TIME_NONE && FMT_LOG_PREAMBLE_TIME <= FMT_LOG_TIME_MICROS,
              "FMT_LOG_PREAMBLE_TIME must be one of FMT_LOG_TIME_*");
static_assert(FMT_LOG_PREAMBLE_LEVEL >= FMT_LOG_LEVEL_TEXT_NONE && FMT_LOG_PREAMBLE_LEVEL <= FMT_LOG_LEVEL_TEXT_FULL,
              "FMT_LOG_PREAMBLE_LEVEL must be one of FMT_LOG_LEVEL_TEXT_*");
static_assert(FMT_LOG_PREAMBLE_SOURCE >= FMT_LOG_SOURCE_NONE && FMT_LOG_PREAMBLE_SOURCE <= FMT_LOG_SOURCE_FILE_LINE_FUNCTION,
              "FMT_LOG_PREAMBLE_SOURCE must be one of FMT_LOG_SOURCE_*");
static_assert(FMT_LOG_BUFFER_SIZE > 0, "FMT_LOG_BUFFER_SIZE must be greater than 0");
static_assert(FMT_LOG_MAX_SINKS > 0, "FMT_LOG_MAX_SINKS must be greater than 0");
