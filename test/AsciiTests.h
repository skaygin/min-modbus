// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Tests of the Modbus ASCII endpoint (src/modbus/ModbusAscii.h): characters go in, characters
// come out. The device is the one of RequestTests.h, which is included before this file.
//
// The frame `:1103006B00037E` is the one whose LRC docs/reference/00-MODBUS-REFERENCE.md
// records as checked (11 03 00 6B 00 03 -> 7E). The other LRCs here were computed apart from
// the library, as the two's complement of the sum of the bytes.
#ifndef MINMODBUS_ASCII_TESTS_H
#define MINMODBUS_ASCII_TESTS_H

#include <Arduino.h>
#include <unity.h>
#include <MinModbus.h>
#include "TesterStream.h"

static TesterStream asciiLine;
static uint8_t asciiFrame[MODBUS_FRAME_SIZE];
static ModbusAscii asciiDevice(asciiLine, rqMap, 0x11, asciiFrame);

// sends a text and polls once; returns what the device wrote
static const char *asciiSend(const char *text, bool expectHandled)
{
    asciiLine.input(text);
    bool handled = asciiDevice.poll();
    TEST_ASSERT_EQUAL_UINT8(expectHandled, handled);
    return asciiLine.response();
}

// answered with exactly this text
#define ASCII_ANSWER(request, answer) TEST_ASSERT_EQUAL_STRING((answer), asciiSend((request), true))
// not for this device, or damaged: nothing is written
#define ASCII_SILENCE(request) TEST_ASSERT_EQUAL_STRING("", asciiSend((request), false))

// the registers of the specification's example for function code 03
static void asciiSetUp(void)
{
    rqHold[7] = 0x022B;
    rqHold[8] = 0x0000;
    rqHold[9] = 0x0064;
    memset(rqLow, 0, sizeof(rqLow));
    asciiDevice.setAddress(0x11);
}

static const char ASCII_READ[] = ":1103006B00037E\r\n";
static const char ASCII_READ_ANSWER[] = ":110306022B0000006455\r\n";

void test_ascii_request_and_answer(void)
{
    asciiSetUp();
    ASCII_ANSWER(ASCII_READ, ASCII_READ_ANSWER);
    // lower-case digits are accepted; the answer is in upper case
    ASCII_ANSWER(":1103006b00037e\r\n", ASCII_READ_ANSWER);
    // a write: register 1 = 0x0003; the answer is the request
    ASCII_ANSWER(":110600010003E5\r\n", ":110600010003E5\r\n");
    TEST_ASSERT_EQUAL_HEX16(0x0003, rqLow[1]);
    // an exception is an answer too: function code 07 is not built
    ASCII_ANSWER(":1107E8\r\n", ":11870167\r\n");
    // a missing address
    ASCII_ANSWER(":11035555000141\r\n", ":1183026A\r\n");
}

void test_ascii_not_for_this_device(void)
{
    asciiSetUp();
    // another address: 0x12, LRC 7D
    ASCII_SILENCE(":1203006B00037D\r\n");
    // a write to another address changes nothing
    ASCII_SILENCE(":120600010003E4\r\n");
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqLow[1]);
    // the address can be changed
    asciiDevice.setAddress(0x12);
    TEST_ASSERT_EQUAL_UINT8(0x12, asciiDevice.address());
    ASCII_ANSWER(":1203006B00037D\r\n", ":120306022B0000006454\r\n");
    ASCII_SILENCE(ASCII_READ);
}

void test_ascii_damaged_frames(void)
{
    asciiSetUp();
    // wrong LRC
    ASCII_SILENCE(":1103006B00037F\r\n");
    ASCII_SILENCE(":110600010003E6\r\n");
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqLow[1]);
    // a character that is not a hex digit
    ASCII_SILENCE(":1103006G00037E\r\n");
    ASCII_SILENCE(":1103 006B00037E\r\n");
    // an odd number of digits
    ASCII_SILENCE(":1103006B00037E0\r\n");
    ASCII_SILENCE(":103006B00037E\r\n");
    // the end is CR and then LF, nothing else
    ASCII_SILENCE(":1103006B00037E\n");
    ASCII_SILENCE(":1103006B00037E\r\r\n");
    ASCII_SILENCE(":1103006B00037E\rX\n");
    // too short to be a request: nothing, an address, an address and an LRC
    ASCII_SILENCE(":\r\n");
    ASCII_SILENCE(":11\r\n");
    ASCII_SILENCE(":11EF\r\n");
    // without the colon
    ASCII_SILENCE("1103006B00037E\r\n");
    // after all of that the device still answers
    ASCII_ANSWER(ASCII_READ, ASCII_READ_ANSWER);
}

void test_ascii_colon_starts_a_frame(void)
{
    asciiSetUp();
    // an unfinished frame is dropped when the next one begins, at any point of it
    ASCII_ANSWER(":1103006B:1103006B00037E\r\n", ASCII_READ_ANSWER);
    ASCII_ANSWER(":1:1103006B00037E\r\n", ASCII_READ_ANSWER);
    ASCII_ANSWER(":1103006B00037E\r:1103006B00037E\r\n", ASCII_READ_ANSWER);
    ASCII_ANSWER("::1103006B00037E\r\n", ASCII_READ_ANSWER);
    // noise between frames is ignored
    ASCII_ANSWER("\r\n\r\nxyz 123" ":1103006B00037E\r\n", ASCII_READ_ANSWER);
}

void test_ascii_in_pieces(void)
{
    asciiSetUp();
    // a frame that arrives over several calls is answered when its LF comes
    ASCII_SILENCE(":");
    ASCII_SILENCE("1103006");
    ASCII_SILENCE("B00037E");
    ASCII_SILENCE("\r");
    ASCII_ANSWER("\n", ASCII_READ_ANSWER);
    // one character for each call
    for (const char *p = ASCII_READ; p[1]; p++)
    {
        asciiLine.inputChar(*p);
        TEST_ASSERT_FALSE(asciiDevice.poll());
    }
    TEST_ASSERT_EQUAL_UINT16(0, asciiLine.responseLength());
    ASCII_ANSWER("\n", ASCII_READ_ANSWER);
    // nothing to read: nothing happens
    TEST_ASSERT_FALSE(asciiDevice.poll());
    // two requests at once: one for each call
    asciiLine.input(ASCII_READ);
    ASCII_ANSWER(":110600010003E5\r\n", ASCII_READ_ANSWER);
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqLow[1]);
    TEST_ASSERT_TRUE(asciiDevice.poll());
    TEST_ASSERT_EQUAL_STRING(":110600010003E5\r\n", asciiLine.response());
    TEST_ASSERT_EQUAL_HEX16(0x0003, rqLow[1]);
}

void test_ascii_broadcast(void)
{
    asciiSetUp();
    // 06 to address 0 is carried out and not answered: LRC F6
    asciiLine.input(":000600010003F6\r\n");
    TEST_ASSERT_TRUE(asciiDevice.poll());
    TEST_ASSERT_EQUAL_STRING("", asciiLine.response());
    TEST_ASSERT_EQUAL_HEX16(0x0003, rqLow[1]);
    // 16: two registers from address 1 (000A 0102), LRC DC
    asciiLine.input(":0010000100020400" "0A0102DC\r\n");
    TEST_ASSERT_TRUE(asciiDevice.poll());
    TEST_ASSERT_EQUAL_STRING("", asciiLine.response());
    TEST_ASSERT_EQUAL_HEX16(0x000A, rqLow[1]);
    TEST_ASSERT_EQUAL_HEX16(0x0102, rqLow[2]);
    // 05 and 15: coil 0xAC on (LRC 50), then coils 0x13 to 0x1C = CD 01 (LRC 04)
    memset(rqCoils, 0, sizeof(rqCoils));
    asciiLine.input(":000500ACFF0050\r\n");
    TEST_ASSERT_TRUE(asciiDevice.poll());
    TEST_ASSERT_TRUE(rqGetBit(rqCoils, 0xAC));
    asciiLine.input(":000F0013000A02CD0104\r\n");
    TEST_ASSERT_TRUE(asciiDevice.poll());
    TEST_ASSERT_TRUE(rqGetBit(rqCoils, 0x13));
    TEST_ASSERT_FALSE(rqGetBit(rqCoils, 0x14));
    TEST_ASSERT_EQUAL_STRING("", asciiLine.response());
    // a broadcast that is refused is not answered either: 06 to a read-only register, LRC F3
    asciiLine.input(":000600060001F3\r\n");
    TEST_ASSERT_TRUE(asciiDevice.poll());
    TEST_ASSERT_EQUAL_STRING("", asciiLine.response());
    // a broadcast read is dropped: 03 (LRC 8F), and so is a code that is not built: 07 (LRC F9)
    ASCII_SILENCE(":0003006B00038F\r\n");
    ASCII_SILENCE(":0007F9\r\n");
}

#if MODBUS_FRAME_SIZE == 256
// writes `text` as it is and then `count` times the two digits of `byte`
static void asciiInputBytes(const char *text, uint8_t byte, uint16_t count)
{
    static const char digits[] = "0123456789ABCDEF";
    asciiLine.input(text);
    while (count--)
    {
        asciiLine.inputChar(digits[byte >> 4]);
        asciiLine.inputChar(digits[byte & 15]);
    }
}

void test_ascii_longest_frames(void)
{
    asciiSetUp();
    // the longest request: 16 with 123 registers of 0x5A5A from 0x1000; 513 characters, LRC E2
    memset(rqBig, 0, sizeof(rqBig));
    asciiInputBytes(":11101000007BF6", 0x5A, 246);
    ASCII_ANSWER("E2\r\n", ":11101000007B54\r\n");
    TEST_ASSERT_EQUAL_HEX16(0x5A5A, rqBig[0]);
    TEST_ASSERT_EQUAL_HEX16(0x5A5A, rqBig[122]);
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqBig[123]);
    // the longest answer: 03 with 125 registers; 1 + 2 * (1 + 252 + 1) + 2 = 511 characters
    asciiLine.input(":11031000007D5F\r\n");
    TEST_ASSERT_TRUE(asciiDevice.poll());
    TEST_ASSERT_EQUAL_UINT16(511, asciiLine.responseLength());
    const char *answer = asciiLine.response();
    TEST_ASSERT_EQUAL_STRING_LEN(":1103FA5A5A", answer, 11);
    TEST_ASSERT_EQUAL_STRING("\r\n", answer + 509);
    // the longest frame the specification allows, a PDU of 253 bytes, is received whole: a
    // function code that is not built (0x41) with 252 bytes of data is answered with exception 01
    asciiInputBytes(":1141", 0x00, 252);
    ASCII_ANSWER("AE\r\n", ":11C1012D\r\n");
    // one byte more than the buffer holds: dropped, though its LRC is right
    // (16 with 124 registers is 255 bytes of address and PDU, 256 with the LRC, which is 2B)
    memset(rqBig, 0, sizeof(rqBig));
    asciiInputBytes(":11101000007CF8", 0x5A, 248);
    ASCII_SILENCE("2B\r\n");
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqBig[0]);
    // and far too long
    asciiInputBytes(":1110", 0x00, 290);
    ASCII_SILENCE("\r\n");
    ASCII_ANSWER(ASCII_READ, ASCII_READ_ANSWER);
}
#endif

void test_ascii_two_endpoints(void)
{
    asciiSetUp();
    // a second port with its own address serves the same map
    static TesterStream otherLine;
    static uint8_t otherFrame[MODBUS_FRAME_SIZE];
    static ModbusAscii otherDevice(otherLine, rqMap, 0x20, otherFrame);
    // half a frame on the first port does not disturb the second
    asciiLine.input(":1103006B");
    TEST_ASSERT_FALSE(asciiDevice.poll());
    otherLine.input(":200600010003D6\r\n");
    TEST_ASSERT_TRUE(otherDevice.poll());
    TEST_ASSERT_EQUAL_STRING(":200600010003D6\r\n", otherLine.response());
    TEST_ASSERT_EQUAL_HEX16(0x0003, rqLow[1]);
    // the first port goes on where it was and reads what the second wrote
    ASCII_ANSWER("00037E\r\n", ASCII_READ_ANSWER);
    ASCII_ANSWER(":110300010001EA\r\n", ":1103020003E7\r\n");
    TEST_ASSERT_EQUAL_STRING("", otherLine.response());
}

void run_ascii_tests(void)
{
    RUN_TEST(test_ascii_request_and_answer);
    RUN_TEST(test_ascii_not_for_this_device);
    RUN_TEST(test_ascii_damaged_frames);
    RUN_TEST(test_ascii_colon_starts_a_frame);
    RUN_TEST(test_ascii_in_pieces);
    RUN_TEST(test_ascii_broadcast);
#if MODBUS_FRAME_SIZE == 256
    RUN_TEST(test_ascii_longest_frames);
#endif
    RUN_TEST(test_ascii_two_endpoints);
}

#endif // MINMODBUS_ASCII_TESTS_H
