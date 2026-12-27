// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Tests on a board: pio test -e uno (or -e mega).
//
// So far the tests of the register map, the same as on the desktop: there the flash, the RAM
// and the EEPROM are stand-ins, here they are real. EEPROM bytes 16 to 23 are written and put
// back.
#include <Arduino.h>
#include <unity.h>
#include <MinModbus.h>
#include "../MapTests.h"

void setUp(void) {}
void tearDown(void) {}

void setup()
{
    delay(2000); // time for the test runner to open the port
    UNITY_BEGIN();
    run_map_tests();
    UNITY_END();
}

void loop() {}
