// More information about PlatformIO Unit Testing:
// https://docs.platformio.org/en/latest/advanced/unit-testing/index.html

#include <Arduino.h>
#include <string>
#include <cstring>
#include "unity.h"

/*------------------------------------------------------------------------------
 * SETUP AND TEST RUNNER
 *----------------------------------------------------------------------------*/

void setUp(void)
{
}

void tearDown(void)
{
    // Nothing to clean
}

void tests()
{
}

void setup()
{
    // NOTE!!! Wait for >2 secs if board doesn't support software reset via Serial.DTR/RTS
    delay(4000);

    UNITY_BEGIN();
    tests();
    UNITY_END();
}

void loop()
{
}
