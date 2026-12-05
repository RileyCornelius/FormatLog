#pragma once

#include <stdint.h>
#include "common.h"

namespace fmtlog
{
    // Severity of a LogMessage and threshold of a Logger or Sink.
    // A message passes when message.level >= threshold. Off silences all output.
    enum class Level : uint8_t
    {
        Trace = FMT_LOG_LEVEL_TRACE,
        Debug = FMT_LOG_LEVEL_DEBUG,
        Info = FMT_LOG_LEVEL_INFO,
        Warn = FMT_LOG_LEVEL_WARN,
        Error = FMT_LOG_LEVEL_ERROR,
        Critical = FMT_LOG_LEVEL_CRITICAL,
        Off = FMT_LOG_LEVEL_OFF,
    };

    // How a level is rendered in the preamble.
    enum class LevelText : uint8_t
    {
        None = FMT_LOG_LEVEL_TEXT_NONE,
        Letter = FMT_LOG_LEVEL_TEXT_LETTER, // "T"
        Short = FMT_LOG_LEVEL_TEXT_SHORT,   // "TRAC"
        Full = FMT_LOG_LEVEL_TEXT_FULL,     // "TRACE"
    };

    string_view_t levelName(Level level, LevelText text);

} // namespace fmtlog
