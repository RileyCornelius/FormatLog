#include <FormatLog.h>

void setup()
{
    delay(1000);
    Serial.begin(115200);
    // On STM32, add -DENABLE_HWSERIAL1 to the build flags if needed.
    Serial1.begin(115200);

    LOG_ADD_SERIAL_SINK(Serial);
    LOG_ADD_SERIAL_SINK(Serial1);
}

void loop()
{
    LOG_INFO("Uptime: {} ms", millis());
    delay(1000);
}
