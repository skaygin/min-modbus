// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Tests of poll(direction) of both endpoints, for an RS-485 line: when the function that
// switches the transceiver is called. The endpoints, the line and the frames are those of
// AsciiTests.h and RtuTests.h, which are included before this file.
#ifndef MINMODBUS_DIRECTION_TESTS_H
#define MINMODBUS_DIRECTION_TESTS_H

#include <Arduino.h>
#include <unity.h>
#include <MinModbus.h>

// what the line looked like at each call of the direction function
struct DirectionCall
{
    bool send;
    uint16_t written; // characters of the answer written so far
    uint8_t flushes;  // flush() calls so far
};
static DirectionCall directionCalls[4];
static uint8_t directionCount;

static void directionFunction(bool send)
{
    if (directionCount < 4)
        directionCalls[directionCount] = {send, asciiLine.responseLength(), asciiLine.flushcount};
    directionCount++;
}

static void directionSetUp(void)
{
    rtuSetUp();
    asciiSetUp();
    asciiLine.response();
    asciiLine.flushcount = 0;
    directionCount = 0;
}

// the transceiver was switched to sending before the first character, and back after all
// `length` of them were written and the stream was flushed once
static void directionExpectOneAnswer(uint16_t length)
{
    TEST_ASSERT_EQUAL_UINT8(2, directionCount);
    TEST_ASSERT_TRUE(directionCalls[0].send);
    TEST_ASSERT_EQUAL_UINT16(0, directionCalls[0].written);
    TEST_ASSERT_EQUAL_UINT8(0, directionCalls[0].flushes);
    TEST_ASSERT_FALSE(directionCalls[1].send);
    TEST_ASSERT_EQUAL_UINT16(length, directionCalls[1].written);
    TEST_ASSERT_EQUAL_UINT8(1, directionCalls[1].flushes);
    TEST_ASSERT_EQUAL_UINT8(1, asciiLine.flushcount);
}

static void directionExpectNothing(void)
{
    TEST_ASSERT_EQUAL_UINT8(0, directionCount);
    TEST_ASSERT_EQUAL_UINT8(0, asciiLine.flushcount);
    TEST_ASSERT_EQUAL_UINT16(0, asciiLine.responseLength());
}

static bool directionRtu(const char *request)
{
    rtuInput(request);
    TEST_ASSERT_FALSE(rtuDevice.poll(directionFunction));
    delay(RTU_TEST_SILENCE_MS + 5);
    return rtuDevice.poll(directionFunction);
}

void test_direction_rtu(void)
{
    directionSetUp();
    // an answer: 11 bytes
    TEST_ASSERT_TRUE(directionRtu(RTU_READ));
    directionExpectOneAnswer(11);
    rtuExpect(RTU_READ_ANSWER);
    // an exception is an answer: 5 bytes
    directionSetUp();
    TEST_ASSERT_TRUE(directionRtu("11074C22"));
    directionExpectOneAnswer(5);
    rtuExpect("11870183F5");
    // nothing is sent, so the line is left alone: a broadcast, a wrong CRC, another address
    directionSetUp();
    TEST_ASSERT_TRUE(directionRtu("00060001000399DA"));
    TEST_ASSERT_EQUAL_HEX16(0x0003, rqLow[1]);
    directionExpectNothing();
    TEST_ASSERT_FALSE(directionRtu("1103006B00037688"));
    directionExpectNothing();
    TEST_ASSERT_FALSE(directionRtu("1203006B000376B4"));
    directionExpectNothing();
    // nothing to read
    TEST_ASSERT_FALSE(rtuDevice.poll(directionFunction));
    directionExpectNothing();
}

void test_direction_ascii(void)
{
    directionSetUp();
    // an answer: 23 characters
    asciiLine.input(ASCII_READ);
    TEST_ASSERT_TRUE(asciiDevice.poll(directionFunction));
    directionExpectOneAnswer(23);
    TEST_ASSERT_EQUAL_STRING(ASCII_READ_ANSWER, asciiLine.response());
    // an exception is an answer: 11 characters
    directionSetUp();
    asciiLine.input(":1107E8\r\n");
    TEST_ASSERT_TRUE(asciiDevice.poll(directionFunction));
    directionExpectOneAnswer(11);
    TEST_ASSERT_EQUAL_STRING(":11870167\r\n", asciiLine.response());
    // nothing is sent, so the line is left alone: a broadcast, a wrong LRC, another address
    directionSetUp();
    asciiLine.input(":000600010003F6\r\n");
    TEST_ASSERT_TRUE(asciiDevice.poll(directionFunction));
    TEST_ASSERT_EQUAL_HEX16(0x0003, rqLow[1]);
    directionExpectNothing();
    asciiLine.input(":1103006B00037F\r\n");
    TEST_ASSERT_FALSE(asciiDevice.poll(directionFunction));
    directionExpectNothing();
    asciiLine.input(":1203006B00037D\r\n");
    TEST_ASSERT_FALSE(asciiDevice.poll(directionFunction));
    directionExpectNothing();
    // half a frame, then nothing to read
    asciiLine.input(":1103006B");
    TEST_ASSERT_FALSE(asciiDevice.poll(directionFunction));
    TEST_ASSERT_FALSE(asciiDevice.poll(directionFunction));
    directionExpectNothing();
    asciiLine.input("00037E\r\n");
    TEST_ASSERT_TRUE(asciiDevice.poll(directionFunction));
    directionExpectOneAnswer(23);
    asciiLine.response();
}

// poll() without a function does not flush the stream
void test_direction_not_given(void)
{
    directionSetUp();
    rtuInput(RTU_READ);
    TEST_ASSERT_FALSE(rtuDevice.poll());
    TEST_ASSERT_TRUE(rtuPollAfterSilence());
    rtuExpect(RTU_READ_ANSWER);
    ASCII_ANSWER(ASCII_READ, ASCII_READ_ANSWER);
    TEST_ASSERT_EQUAL_UINT8(0, directionCount);
    TEST_ASSERT_EQUAL_UINT8(0, asciiLine.flushcount);
}

void run_direction_tests(void)
{
    RUN_TEST(test_direction_rtu);
    RUN_TEST(test_direction_ascii);
    RUN_TEST(test_direction_not_given);
#ifdef MINMODBUS_NATIVE
    nativeClockManual = false;
#endif
}

#endif // MINMODBUS_DIRECTION_TESTS_H
