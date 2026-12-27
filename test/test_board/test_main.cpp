// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Tests on a board: pio test -e uno (or -e mega).
//
// The tests of the register map, the same as on the desktop: there the flash, the RAM and the
// EEPROM are stand-ins, here they are real. EEPROM bytes 16 to 23 are written and put back.
//
// The tests of the request code run here too where the RAM allows it. They need about 2.5 KB
// (a device with 2000 coils and 125 registers, and the requests themselves), which a Mega has
// and an Uno has not; an Uno runs the map tests only.
#include <Arduino.h>
#include <unity.h>
#include <MinModbus.h>
#include "../MapTests.h"
#if !defined(__AVR__) || RAMEND >= 0x1FFF
#define BOARD_REQUEST_TESTS 1
#include "../RequestTests.h"
#endif

void setUp(void) {}
void tearDown(void) {}

void setup()
{
    delay(2000); // time for the test runner to open the port
    UNITY_BEGIN();
    run_map_tests();
#ifdef BOARD_REQUEST_TESTS
    run_request_tests();
#endif
    UNITY_END();
}

void loop() {}
