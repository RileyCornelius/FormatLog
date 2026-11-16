#include <Arduino.h>
#include "FmtLog.h" // Check FmtLog.h configuration for file storage settings

// === Choose ONE filesystem by uncommenting the appropriate section ===

// * --- SPIFFS --- *
#include <SPIFFS.h>
#define FILE_SYSTEM SPIFFS

// * --- LittleFS --- *
// #include <LittleFS.h>
// #define FILE_SYSTEM LittleFS

// * --- SD --- *
// #include <SD.h>
// #define FILE_SYSTEM SD

// * --- FFat --- *
// #include <FFat.h>
// #define FILE_SYSTEM FFat

// * --- SdFat --- *
// #include "SdFat.h"
// SdFat sd;
// #define SD_CS_PIN SS
// #define FILE_SYSTEM sd

auto logFile = LOG_CREATE_ROTATING_FILE_STORAGE(FILE_SYSTEM);

void setup()
{
    // * --- SPIFFS --- *
    ASSERT(SPIFFS.begin(true));
    LOG_SET_FILE_STORAGE(logFile);

    // * --- LittleFS --- *
    // ASSERT(LittleFS.begin(true));
    // LOG_SET_FILE_STORAGE(logFile);

    // * --- SD --- *
    // SPI.begin();
    // ASSERT(SD.begin(SS, SPI));
    // LOG_SET_FILE_STORAGE(logFile);

    // * --- FFat --- *
    // ASSERT(FFat.begin(true));
    // LOG_SET_FILE_STORAGE(logFile);

    // * --- SdFat --- *
    // SPI.begin();
    // ASSERT(sd.begin(SD_CS_PIN));
    // LOG_SET_FILE_STORAGE(logFile);

    delay(3000);
    LOG_BEGIN(115200);
    LOG_INFO("File storage initialized");
}

void loop()
{
    static uint32_t lastLog = 0;
    static uint32_t iteration = 0;

    if (millis() - lastLog >= 1000)
    {
        lastLog = millis();
        iteration++;

        LOG_TRACE("Trace - iteration {} uptime: {} ms", iteration, millis()); // Will NOT be stored in log file

        if (iteration % 3 == 0)
        {
            LOG_WARN("Warning - iteration {}", iteration); // Will be stored in log file
        }

        if (iteration % 5 == 0)
        {
            LOG_ERROR("Error - iteration {}", iteration); // Will be stored in log file
        }

        if (iteration % 20 == 0)
        {
            // Ensure file is closed before reading (this flushes any remaining data)
            LOG_CLOSE_FILE();

            // Read and print log file contents
            LOG_PRINTLN("--- Reading Log File (Iteration {}) ---", iteration);
            auto file = FILE_SYSTEM.open(LOG_GET_FILE_PATH().c_str());
            if (file)
            {
                while (file.available())
                {
                    Serial.write(file.read());
                }
                file.close();
                LOG_PRINTLN("--- End of Log File ---");
            }
            else
            {
                LOG_ERROR("Failed to open log file for reading");
            }

            // Clean up log file for next iterations
            FILE_SYSTEM.remove(LOG_GET_FILE_PATH().c_str());
        }
    }
}
