// Logs to Serial, a LittleFS file on ESP32, and UART1 through the ESP-IDF driver.
#include <FormatLog.h>

#if defined(ARDUINO_ARCH_ESP32)
#include <LittleFS.h>
#include <fmtlog/sinks/file_sink.h>

fmtlog::FileSink<fs::LittleFSFS> fileSink(LittleFS, "/log.txt");
#endif

#if defined(ESP_PLATFORM)
fmtlog::IdfUartSink uartSink(UART_NUM_1);
#endif

void setup()
{
    Serial.begin(115200);
    LOG_ADD_SERIAL_SINK(Serial);
    delay(1000);

#if defined(ARDUINO_ARCH_ESP32)
    if (LittleFS.begin(true) && fileSink.open())
    {
        fileSink.setLevel(fmtlog::Level::Warn);
        LOG_ADD_SINK(fileSink);
    }
    else
    {
        LOG_ERROR("Failed to open log file");
    }
#endif

#if defined(ESP_PLATFORM)
    // Serial1.begin() installs the ESP-IDF UART driver that IdfUartSink writes through.
    Serial1.begin(115200);
    LOG_ADD_SINK(uartSink);
#endif

    LOG_SET_FLUSH_LEVEL(fmtlog::Level::Warn);

    LOG_INFO("Sent to every sink except the file");
    LOG_WARN("Sent to every sink and flushed");
}

void loop()
{
    LOG_INFO("Uptime: {} ms", millis());
    delay(1000);
}
