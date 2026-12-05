#pragma once

/**
 * Include this header AFTER FormatLog.h in a .cpp file to disable all
 * logging and print output macros in that translation unit only.
 */

#undef FMT_LOG_TRACE
#define FMT_LOG_TRACE(...) ((void)0)

#undef FMT_LOG_DEBUG
#define FMT_LOG_DEBUG(...) ((void)0)

#undef FMT_LOG_INFO
#define FMT_LOG_INFO(...) ((void)0)

#undef FMT_LOG_WARN
#define FMT_LOG_WARN(...) ((void)0)

#undef FMT_LOG_ERROR
#define FMT_LOG_ERROR(...) ((void)0)

#undef FMT_LOG_CRITICAL
#define FMT_LOG_CRITICAL(...) ((void)0)

#undef FMT_LOG_PRINT
#define FMT_LOG_PRINT(...) ((void)0)

#undef FMT_LOG_PRINTLN
#define FMT_LOG_PRINTLN(...) ((void)0)

#if defined(FMT_LOG_SHORT_MACROS) && FMT_LOG_SHORT_MACROS

#undef LOG_TRACE
#define LOG_TRACE(...) ((void)0)

#undef LOG_DEBUG
#define LOG_DEBUG(...) ((void)0)

#undef LOG_INFO
#define LOG_INFO(...) ((void)0)

#undef LOG_WARN
#define LOG_WARN(...) ((void)0)

#undef LOG_ERROR
#define LOG_ERROR(...) ((void)0)

#undef LOG_CRITICAL
#define LOG_CRITICAL(...) ((void)0)

#undef LOG_PRINT
#define LOG_PRINT(...) ((void)0)

#undef LOG_PRINTLN
#define LOG_PRINTLN(...) ((void)0)

#endif // FMT_LOG_SHORT_MACROS
