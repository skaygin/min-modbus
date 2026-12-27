// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Tests of the Modbus RTU endpoint (src/modbus/ModbusRtu.h): bytes go in, time passes, bytes
// come out. The device is the one of RequestTests.h, and the line and the frame buffer are
// those of AsciiTests.h, which are included before this file: an RTU and an ASCII endpoint
// share them here as they can in a sketch.
//
// Frames are written as hex digits, the two CRC bytes last. The CRCs were computed apart from
// the library, in Python after the steps of "MODBUS over Serial Line" V1.02, section 6.2.2,
// and again with pymodbus 3.17.0; both gave the same. The specification's own example, the
// frame 02 07 with the CRC bytes 41 12, is the first frame tested.
//
// Time: on the desktop the tests stop the clock and move it with delay(); on a board delay()
// waits. The silence that ends a frame is set far longer than a board needs between two
// lines of a test.
#ifndef MINMODBUS_RTU_TESTS_H
#define MINMODBUS_RTU_TESTS_H

#include <Arduino.h>
#include <unity.h>
#include <MinModbus.h>
#include "TesterStream.h"

#define RTU_TEST_SILENCE_MS 20

static ModbusRtu rtuDevice(asciiLine, rqMap, 0x11, asciiFrame, RTU_TEST_SILENCE_MS * 1000UL);

static uint8_t rtuHexDigit(char c)
{
    return (uint8_t)(c <= '9' ? c - '0' : c - 'A' + 10);
}

// bytes for the device to read, written as pairs of hex digits
static void rtuInput(const char *hex)
{
    for (; hex[0] && hex[1]; hex += 2)
        asciiLine.inputChar((char)((rtuHexDigit(hex[0]) << 4) | rtuHexDigit(hex[1])));
}

// the same byte `count` times
static void rtuInputBytes(uint8_t byte, uint16_t count)
{
    while (count--)
        asciiLine.inputChar((char)byte);
}

// lets the silence that ends a frame pass, then polls
static bool rtuPollAfterSilence(void)
{
    delay(RTU_TEST_SILENCE_MS + 5);
    return rtuDevice.poll();
}

// what the device wrote is exactly these bytes
static void rtuExpect(const char *hex)
{
    uint16_t length = asciiLine.responseLength();
    const uint8_t *answer = (const uint8_t *)asciiLine.response();
    TEST_ASSERT_EQUAL_UINT16(strlen(hex) / 2, length);
    for (uint16_t i = 0; i < length; i++)
        TEST_ASSERT_EQUAL_HEX8((rtuHexDigit(hex[2 * i]) << 4) | rtuHexDigit(hex[2 * i + 1]), answer[i]);
}

// The bytes arrive, the line falls silent, and then:
// the device answers with exactly these bytes
static void rtuAnswer(const char *request, const char *answer)
{
    rtuInput(request);
    TEST_ASSERT_FALSE(rtuDevice.poll()); // the bytes are read; the frame has not ended
    TEST_ASSERT_EQUAL_UINT16(0, asciiLine.responseLength());
    TEST_ASSERT_TRUE(rtuPollAfterSilence());
    rtuExpect(answer);
}

// nothing is written: not for this device, or damaged
static void rtuSilence(const char *request)
{
    rtuInput(request);
    TEST_ASSERT_FALSE(rtuDevice.poll());
    TEST_ASSERT_FALSE(rtuPollAfterSilence());
    TEST_ASSERT_EQUAL_UINT16(0, asciiLine.responseLength());
}

// a broadcast: carried out, nothing written
static void rtuBroadcast(const char *request)
{
    rtuInput(request);
    TEST_ASSERT_FALSE(rtuDevice.poll());
    TEST_ASSERT_TRUE(rtuPollAfterSilence());
    TEST_ASSERT_EQUAL_UINT16(0, asciiLine.responseLength());
}

// the registers of the specification's example for function code 03
static void rtuSetUp(void)
{
#ifdef MINMODBUS_NATIVE
    nativeClockManual = true;
#endif
    rqHold[7] = 0x022B;
    rqHold[8] = 0x0000;
    rqHold[9] = 0x0064;
    memset(rqLow, 0, sizeof(rqLow));
    rtuDevice.setAddress(0x11);
    rtuDevice.setSilence(RTU_TEST_SILENCE_MS * 1000UL);
}

static const char RTU_READ[] = "1103006B00037687";
static const char RTU_READ_ANSWER[] = "110306022B00000064C8BA";

void test_rtu_crc_of_the_specification(void)
{
    rtuSetUp();
    // 02 07 has the CRC bytes 41 12 (Serial Line V1.02, 6.2.2). Function code 07 is not
    // built, so the device, as address 2, answers with exception 01: a right CRC is answered
    rtuDevice.setAddress(0x02);
    rtuAnswer("02074112", "028701" "7230");
    // and the bytes the other way round are not
    rtuSilence("02071241");
}

void test_rtu_request_and_answer(void)
{
    rtuSetUp();
    rtuAnswer(RTU_READ, RTU_READ_ANSWER);
    // a write: register 1 = 0x0003; the answer is the request
    rtuAnswer("1106000100039A9B", "1106000100039A9B");
    TEST_ASSERT_EQUAL_HEX16(0x0003, rqLow[1]);
    // an exception is an answer too: function code 07 is not built
    rtuAnswer("11074C22", "11870183F5");
    // a missing address
    rtuAnswer("1103555500018746", "118302C134");
    // nothing to read and nothing begun: nothing happens, however long
    TEST_ASSERT_FALSE(rtuDevice.poll());
    TEST_ASSERT_FALSE(rtuPollAfterSilence());
}

void test_rtu_not_for_this_device(void)
{
    rtuSetUp();
    rtuSilence("1203006B000376B4");
    // a write to another address changes nothing
    rtuSilence("1206000100039AA8");
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqLow[1]);
    // the address can be changed
    rtuDevice.setAddress(0x12);
    TEST_ASSERT_EQUAL_UINT8(0x12, rtuDevice.address());
    rtuAnswer("1203006B000376B4", "120306022B00000064DC4A");
    rtuSilence(RTU_READ);
}

void test_rtu_damaged_frames(void)
{
    rtuSetUp();
    // wrong CRC: one bit, and the two bytes exchanged
    rtuSilence("1103006B00037688");
    rtuSilence("1103006B00038776");
    rtuSilence("1106000100039A9A");
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqLow[1]);
    // a changed data byte under the old CRC
    rtuSilence("1106000100049A9B");
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqLow[1]);
    // too short to be a request: one, two and three bytes
    rtuSilence("11");
    rtuSilence("1107");
    rtuSilence("11074C");
    // a frame cut short
    rtuSilence("1103006B0003");
    rtuSilence("1103006B000376");
    // two frames without a silence between them are one frame, and that is not a good one
    rtuInput(RTU_READ);
    rtuSilence(RTU_READ);
    // after all of that the device still answers
    rtuAnswer(RTU_READ, RTU_READ_ANSWER);
}

void test_rtu_frame_ends_on_silence(void)
{
    rtuSetUp();
    // a frame that arrives over several calls, with pauses shorter than the silence
    rtuInput("1103");
    TEST_ASSERT_FALSE(rtuDevice.poll());
    delay(RTU_TEST_SILENCE_MS / 4);
    TEST_ASSERT_FALSE(rtuDevice.poll());
    rtuInput("006B00");
    TEST_ASSERT_FALSE(rtuDevice.poll());
    delay(RTU_TEST_SILENCE_MS / 4);
    rtuInput("037687");
    TEST_ASSERT_FALSE(rtuDevice.poll());
    // not yet: the silence counts from the last byte
    delay(RTU_TEST_SILENCE_MS / 4);
    TEST_ASSERT_FALSE(rtuDevice.poll());
    TEST_ASSERT_EQUAL_UINT16(0, asciiLine.responseLength());
    TEST_ASSERT_TRUE(rtuPollAfterSilence());
    rtuExpect(RTU_READ_ANSWER);
    // the same frame with a pause as long as the silence in it is two pieces, both dropped
    rtuInput("1103006B");
    TEST_ASSERT_FALSE(rtuDevice.poll());
    TEST_ASSERT_FALSE(rtuPollAfterSilence());
    rtuSilence("00037687");
    // a longer silence can be set
    rtuDevice.setSilence(4 * RTU_TEST_SILENCE_MS * 1000UL);
    rtuInput(RTU_READ);
    TEST_ASSERT_FALSE(rtuDevice.poll());
    TEST_ASSERT_FALSE(rtuPollAfterSilence());
    TEST_ASSERT_FALSE(rtuPollAfterSilence());
    delay(2 * RTU_TEST_SILENCE_MS);
    TEST_ASSERT_TRUE(rtuDevice.poll());
    rtuExpect(RTU_READ_ANSWER);
}

void test_rtu_broadcast(void)
{
    rtuSetUp();
    // 06 to address 0 is carried out and not answered
    rtuBroadcast("00060001000399DA");
    TEST_ASSERT_EQUAL_HEX16(0x0003, rqLow[1]);
    // 16: two registers from address 1 (000A 0102)
    rtuBroadcast("00100001000204000A010296CC");
    TEST_ASSERT_EQUAL_HEX16(0x000A, rqLow[1]);
    TEST_ASSERT_EQUAL_HEX16(0x0102, rqLow[2]);
    // 05 and 15: coil 0xAC on, then coils 0x13 to 0x1C = CD 01
    memset(rqCoils, 0, sizeof(rqCoils));
    rtuBroadcast("000500ACFF004DCA");
    TEST_ASSERT_TRUE(rqGetBit(rqCoils, 0xAC));
    rtuBroadcast("000F0013000A02CD017F5B");
    TEST_ASSERT_TRUE(rqGetBit(rqCoils, 0x13));
    TEST_ASSERT_FALSE(rqGetBit(rqCoils, 0x14));
    // a broadcast that is refused is not answered either: 06 to a read-only register
    rtuBroadcast("000600060001A9DA");
    // a broadcast read is dropped, and so is a code that is not built
    rtuSilence("0003006B000375C6");
    rtuSilence("00074072");
}

#if MODBUS_FRAME_SIZE == 256
void test_rtu_longest_frames(void)
{
    rtuSetUp();
    // 16 with 123 registers of 0x5A5A from 0x1000: 255 bytes
    memset(rqBig, 0, sizeof(rqBig));
    rtuInput("11101000007BF6");
    rtuInputBytes(0x5A, 246);
    rtuAnswer("1DC3", "11101000007B867A");
    TEST_ASSERT_EQUAL_HEX16(0x5A5A, rqBig[0]);
    TEST_ASSERT_EQUAL_HEX16(0x5A5A, rqBig[122]);
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqBig[123]);
    // the longest answer: 03 with 125 registers, 255 bytes
    rtuInput("11031000007D83BB");
    TEST_ASSERT_FALSE(rtuDevice.poll());
    TEST_ASSERT_TRUE(rtuPollAfterSilence());
    TEST_ASSERT_EQUAL_UINT16(255, asciiLine.responseLength());
    const uint8_t *answer = (const uint8_t *)asciiLine.response();
    TEST_ASSERT_EQUAL_HEX8(0x11, answer[0]);
    TEST_ASSERT_EQUAL_HEX8(0x03, answer[1]);
    TEST_ASSERT_EQUAL_HEX8(0xFA, answer[2]);
    TEST_ASSERT_EQUAL_HEX8(0x5A, answer[3]);
    // the longest frame the specification allows, 256 bytes, is received whole: a function
    // code that is not built (0x41) with 252 bytes of data is answered with exception 01
    rtuInput("1141");
    rtuInputBytes(0x00, 252);
    rtuAnswer("653F", "11C101B195");
    // one byte more than the buffer holds: dropped, though its CRC is right
    // (16 with 124 registers is 257 bytes)
    memset(rqBig, 0, sizeof(rqBig));
    rtuInput("11101000007CF8");
    rtuInputBytes(0x5A, 248);
    rtuSilence("B482");
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqBig[0]);
    // and far too long: 294 bytes with a right CRC
    rtuInput("1110");
    rtuInputBytes(0x00, 290);
    rtuSilence("3394");
    rtuAnswer(RTU_READ, RTU_READ_ANSWER);
}
#endif

void test_rtu_and_ascii_share_a_buffer(void)
{
    rtuSetUp();
    asciiSetUp();
    // the two endpoints have the same line and the same frame buffer; the sketch polls one
    rtuAnswer(RTU_READ, RTU_READ_ANSWER);
    ASCII_ANSWER(ASCII_READ, ASCII_READ_ANSWER);
    rtuAnswer("1106000100039A9B", "1106000100039A9B");
    ASCII_ANSWER(":110300010001EA\r\n", ":1103020003E7\r\n");
    rtuAnswer("110300010001D75A", "11030200033986");
}

#ifdef MINMODBUS_NATIVE
// micros() starts again from 0 after about 71 minutes: a frame that straddles that still ends
void test_rtu_clock_wraps(void)
{
    rtuSetUp();
    nativeClockMicros = 0xFFFFFFF0UL;
    rtuAnswer(RTU_READ, RTU_READ_ANSWER);
    nativeClockMicros = 0xFFFFFFF0UL;
    rtuInput(RTU_READ);
    TEST_ASSERT_FALSE(rtuDevice.poll());
    nativeClockMicros += 1000; // past the wrap, and too early
    TEST_ASSERT_FALSE(rtuDevice.poll());
    TEST_ASSERT_TRUE(rtuPollAfterSilence());
    rtuExpect(RTU_READ_ANSWER);
}

void test_rtu_silence_for_a_baud_rate(void)
{
    // 3.5 characters of 11 bits, rounded up (docs/reference/20-serial-line.md, section 3)
    TEST_ASSERT_EQUAL_UINT32(4011, MODBUS_RTU_SILENCE(9600));
    TEST_ASSERT_EQUAL_UINT32(2006, MODBUS_RTU_SILENCE(19200));
    TEST_ASSERT_EQUAL_UINT32(32084, MODBUS_RTU_SILENCE(1200));
    TEST_ASSERT_EQUAL_UINT32(128334, MODBUS_RTU_SILENCE(300));
    // above 19200 baud the fixed 1.750 ms
    TEST_ASSERT_EQUAL_UINT32(1750, MODBUS_RTU_SILENCE(38400));
    TEST_ASSERT_EQUAL_UINT32(1750, MODBUS_RTU_SILENCE(115200));
}
#endif

void run_rtu_tests(void)
{
    RUN_TEST(test_rtu_crc_of_the_specification);
    RUN_TEST(test_rtu_request_and_answer);
    RUN_TEST(test_rtu_not_for_this_device);
    RUN_TEST(test_rtu_damaged_frames);
    RUN_TEST(test_rtu_frame_ends_on_silence);
    RUN_TEST(test_rtu_broadcast);
#if MODBUS_FRAME_SIZE == 256
    RUN_TEST(test_rtu_longest_frames);
#endif
    RUN_TEST(test_rtu_and_ascii_share_a_buffer);
#ifdef MINMODBUS_NATIVE
    RUN_TEST(test_rtu_clock_wraps);
    RUN_TEST(test_rtu_silence_for_a_baud_rate);
    nativeClockManual = false;
#endif
}

#endif // MINMODBUS_RTU_TESTS_H
