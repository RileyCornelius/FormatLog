// Logs through the default logger on Serial.
#include <FormatLog.h>

void setup()
{
    Serial.begin(115200);
    LOG_ADD_SERIAL_SINK(Serial);
    delay(1000);

    fmtlog::instance().print("Starting up...\n");

    LOG_TRACE("Trace message");
    LOG_DEBUG("Debug value: {}", 42);
    LOG_INFO("Hello, {}!", "world");
    LOG_WARN("Voltage low: {:.2f} V", 3.21);
    LOG_ERROR("Sensor {} not responding", 3);
    LOG_CRITICAL("Out of memory");

    LOG_PRINT("print() writes raw text ");
    LOG_PRINTLN("and println() ends the line");
    LOG_PRINTLN();

    LOG_SET_LEVEL(fmtlog::Level::Warn);
    LOG_INFO("Hidden below Warn");
    LOG_WARN("Shown at Warn");
    LOG_SET_LEVEL(fmtlog::Level::Trace);
}

void loop()
{
    LOG_INFO("Uptime: {} ms", millis());
    delay(1000);
}
