#include <FormatLog.h>

#if defined(ARDUINO_ARCH_ESP32) || defined(ARDUINO_ARCH_RP2040)
#include <LittleFS.h>
#include <fmtlog/sinks/rotating_file_sink.h>
#else
#error "This example requires an ESP32 or Raspberry Pi Pico."
#endif

#define LOG_PATH "/log.txt"
#define LOG_MAX_SIZE 1024
#define LOG_MAX_FILES 3

fmtlog::RotatingFileSink<fs::FS> fileSink(LittleFS, LOG_PATH, LOG_MAX_SIZE, LOG_MAX_FILES);

void setup()
{
    Serial.begin(115200);
    LOG_ADD_SERIAL_SINK(Serial);

    if (LittleFS.begin() && fileSink.open())
        LOG_ADD_SINK(fileSink);
    else
        LOG_ERROR("File logging unavailable");
}

void loop()
{
    LOG_INFO("Uptime: {} ms", millis());
    LOG_FLUSH();
    delay(1000);
}
