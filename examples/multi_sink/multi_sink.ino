#include <FormatLog.h>

#if defined(ARDUINO_ARCH_ESP32)
#include <LittleFS.h>
#include <fmtlog/sinks/file_sink.h>

fmtlog::FileSink<fs::LittleFSFS> fileSink(LittleFS, "/log.txt");
#endif

void setup()
{
    delay(1000);
    Serial.begin(115200);
    LOG_ADD_SERIAL_SINK(Serial);

#if defined(ARDUINO_ARCH_ESP32)
    LOG_ADD_SINK(fileSink);

    if (!LittleFS.begin(false) || !fileSink.open())
    {
        LOG_ERROR("Failed to mount LittleFS");
    }
#endif
}

void loop()
{
    LOG_INFO("Uptime: {} ms", millis());
    delay(1000);
}
