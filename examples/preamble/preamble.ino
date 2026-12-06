// Replaces the default preamble with custom PreambleOptions and ANSI color.
#include <FormatLog.h>

fmtlog::PreambleOptions colorOptions()
{
    fmtlog::PreambleOptions options;
    options.time = fmtlog::TimeFormat::Millis;
    options.level = fmtlog::LevelText::Full;
    options.source = fmtlog::SourceFormat::FileLineFunction;
    options.color = true;
    return options;
}

fmtlog::PreambleFormatter colorFormatter(colorOptions());
fmtlog::PrintSink serialSink(Serial);

void setup()
{
    Serial.begin(115200);
    LOG_ADD_SINK(serialSink);
    delay(1000);

    LOG_INFO("Default preamble");

    serialSink.setFormatter(colorFormatter);
    LOG_TRACE("Trace");
    LOG_DEBUG("Debug");
    LOG_INFO("Info");
    LOG_WARN("Warn");
    LOG_ERROR("Error");
    LOG_CRITICAL("Critical");
}

void loop() {}
