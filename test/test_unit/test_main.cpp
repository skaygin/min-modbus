// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Desktop unit tests: pio test -e native. The register map, the request code and the ASCII and
// RTU endpoints (../MapTests.h, ../RequestTests.h, ../AsciiTests.h, ../RtuTests.h, also run on
// a board), and that
// the desktop build itself works: the version macros, and the Stream made for tests.
#include <Arduino.h>
#include <unity.h>
#include <stdio.h>
#include <MinModbus.h>
#include "../TesterStream.h"
#include "../MapTests.h"
#include "../RequestTests.h"
#include "../AsciiTests.h"
#include "../RtuTests.h"
#include "../DirectionTests.h"

TesterStream tester;

void setUp(void) {}
void tearDown(void) {}

// the version text is made of the three numbers
void test_version_macros(void)
{
    char text[16];
    snprintf(text, sizeof(text), "%d.%d.%d", MINMODBUS_VERSION_MAJOR, MINMODBUS_VERSION_MINOR, MINMODBUS_VERSION_PATCH);
    TEST_ASSERT_EQUAL_STRING(text, MINMODBUS_VERSION);
}

void test_tester_stream(void)
{
    // nothing to read at first
    TEST_ASSERT_EQUAL_INT(0, tester.available());
    TEST_ASSERT_EQUAL_INT(-1, tester.read());
    // what the test puts in is read in order; text in F() is read from "flash"
    tester.input(F(":0"));
    tester.input("1");
    TEST_ASSERT_EQUAL_INT(':', tester.peek());
    TEST_ASSERT_EQUAL_INT(':', tester.read());
    TEST_ASSERT_EQUAL_INT('0', tester.read());
    TEST_ASSERT_EQUAL_INT('1', tester.read());
    TEST_ASSERT_EQUAL_INT(-1, tester.read());
    // what is written, also through Print, is kept for the test
    tester.write('A');
    tester.print(0x1F, HEX);
    tester.print(F("\r\n"));
    TEST_ASSERT_EQUAL_UINT16(5, tester.responseLength());
    TEST_ASSERT_EQUAL_STRING("A1F\r\n", tester.response());
    TEST_ASSERT_EQUAL_STRING("", tester.response());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_version_macros);
    RUN_TEST(test_tester_stream);
    run_map_tests();
    run_request_tests();
    run_ascii_tests();
    run_rtu_tests();
    run_direction_tests();
    UNITY_END();

    return 0;
}
