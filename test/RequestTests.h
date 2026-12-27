// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Tests of the request code (src/modbus/ModbusRequest.h): a request PDU goes in, the response
// PDU comes out. Run on the desktop (test_unit) and on a board (test_board).
//
// The "specification example" requests and responses are the examples of the Modbus
// Application Protocol V1.1b3, sections 6.1 to 6.6, 6.11, 6.12 and 7, as recorded in
// docs/reference/10-application-protocol.md.
#ifndef MINMODBUS_REQUEST_TESTS_H
#define MINMODBUS_REQUEST_TESTS_H

#include <Arduino.h>
#include <unity.h>
#include <MinModbus.h>

// ---- the device ----------------------------------------------------------------------------
static uint8_t rqCoils[250];     // coils 0 to 1999
static uint8_t rqInputs[4];      // discrete inputs 0x00C0 to 0x00DF
static uint16_t rqInputWords[16]; // input registers 0 to 15
static uint16_t rqLow[4];        // holding 0 to 3
static uint8_t rqBytes[2];       // holding 4, 5: one byte each
static uint16_t rqStatus[2];     // holding 6, 7: read-only
static uint16_t rqHold[16];      // holding 0x0064 to 0x0073
static uint16_t rqBig[125];      // holding 0x1000 to 0x107C
static uint16_t rqTop[2];        // holding 0xFFFE, 0xFFFF

// holding 0x2000: accepts up to 1000
static uint16_t rqSetpoint;
static uint8_t rqFunction(const void *, uint8_t, uint16_t *value, bool write)
{
    if (!write)
        *value = rqSetpoint;
    else if (*value > 1000)
        return MODBUS_ILLEGAL_DATA_VALUE;
    else
        rqSetpoint = *value;
    return MODBUS_OK;
}

static const ModbusEntry rqCoilEntries[] PROGMEM = {
    // 2000 coils take eight entries: an entry has at most 255 items
    MODBUS_RAM_BITS(0, rqCoils, 248),
    MODBUS_RAM_BITS(248, rqCoils + 31, 248),
    MODBUS_RAM_BITS(496, rqCoils + 62, 248),
    MODBUS_RAM_BITS(744, rqCoils + 93, 248),
    MODBUS_RAM_BITS(992, rqCoils + 124, 248),
    MODBUS_RAM_BITS(1240, rqCoils + 155, 248),
    MODBUS_RAM_BITS(1488, rqCoils + 186, 248),
    MODBUS_RAM_BITS(1736, rqCoils + 217, 248),
    MODBUS_RAM_BITS(1984, rqCoils + 248, 16),
};
static const ModbusEntry rqInputEntries[] PROGMEM = {
    MODBUS_RAM_BITS(0x00C0, rqInputs, 32),
};
static const ModbusEntry rqInputWordEntries[] PROGMEM = {
    MODBUS_RAM_WORDS(0x0000, rqInputWords, 16),
};
static const ModbusEntry rqHoldingEntries[] PROGMEM = {
    MODBUS_RAM_WORDS(0x0000, rqLow, 4),
    MODBUS_RAM_BYTES(0x0004, rqBytes, 2),
    MODBUS_READONLY(MODBUS_RAM_WORDS(0x0006, rqStatus, 2)),
    MODBUS_RAM_WORDS(0x0064, rqHold, 16),
    MODBUS_RAM_WORDS(0x1000, rqBig, 125),
    MODBUS_FUNCTION(0x2000, rqFunction, 1),
    MODBUS_RAM_WORDS(0x2001, rqLow, 1),
    MODBUS_RAM_WORDS(0xFFFE, rqTop, 2),
};

static const ModbusMap rqMap PROGMEM = {
    MODBUS_COILS(rqCoilEntries),
    MODBUS_DISCRETE_INPUTS(rqInputEntries),
    MODBUS_INPUT_REGISTERS(rqInputWordEntries),
    MODBUS_HOLDING_REGISTERS(rqHoldingEntries),
};

// a device that has only coils and holding registers, and only reads them
static const ModbusMap rqReadOnlyMap PROGMEM = {
    MODBUS_COILS_READONLY(rqCoilEntries),
    MODBUS_NO_TABLE,
    MODBUS_NO_TABLE,
    MODBUS_HOLDING_REGISTERS_READONLY(rqHoldingEntries),
};

// ---- helpers -------------------------------------------------------------------------------
static uint8_t rqPdu[MODBUS_PDU_SIZE];
static uint8_t rqLength;

// sends `length` bytes as a request to `map`; the response is in rqPdu and rqLength
static uint8_t rqSend(const ModbusMap &map, const uint8_t *request, uint8_t length)
{
    memset(rqPdu, 0xEE, sizeof(rqPdu)); // what the request code does not write stays visible
    memcpy(rqPdu, request, length);
    rqLength = length;
    return modbusRequest(&map, rqPdu, &rqLength);
}

#define RQ_SEND(map, ...) rqSendBytes((map), (const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__}))
static uint8_t rqSendBytes(const ModbusMap &map, const uint8_t *request, uint8_t length)
{
    return rqSend(map, request, length);
}

// the response is exactly these bytes
#define RQ_RESPONSE(...)                                                         \
    do                                                                           \
    {                                                                            \
        const uint8_t expected[] = {__VA_ARGS__};                                \
        TEST_ASSERT_EQUAL_UINT8(sizeof(expected), rqLength);                     \
        TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, rqPdu, sizeof(expected));         \
    } while (0)

// the request is refused with this exception code, and the response says so
#define RQ_REFUSED(code, map, function, ...)                                              \
    do                                                                                    \
    {                                                                                     \
        TEST_ASSERT_EQUAL_UINT8((code), RQ_SEND(map, function, __VA_ARGS__));             \
        RQ_RESPONSE((uint8_t)((function) | 0x80), (code));                                \
    } while (0)

static void rqSetBit(uint8_t *bits, uint16_t index, bool on)
{
    if (on)
        bits[index >> 3] |= (uint8_t)(1 << (index & 7));
    else
        bits[index >> 3] &= (uint8_t)~(1 << (index & 7));
}
static bool rqGetBit(const uint8_t *bits, uint16_t index)
{
    return (bits[index >> 3] >> (index & 7)) & 1;
}
// puts the bits of `bytes`, lowest first, into `count` bits from `index`
static void rqSetBits(uint8_t *bits, uint16_t index, const uint8_t *bytes, uint16_t count)
{
    for (uint16_t i = 0; i < count; i++)
        rqSetBit(bits, index + i, (bytes[i >> 3] >> (i & 7)) & 1);
}

// ---- specification examples ----------------------------------------------------------------
void test_request_read_coils(void)
{
    // coils 20 to 38 (address 0x13, 19 coils): CD 6B 05, the unused bits of the last byte 0
    memset(rqCoils, 0, sizeof(rqCoils));
    static const uint8_t state[] = {0xCD, 0x6B, 0x05};
    rqSetBits(rqCoils, 0x13, state, 19);
    rqSetBit(rqCoils, 0x12, true); // the neighbours are not in the answer
    rqSetBit(rqCoils, 0x26, true);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x01, 0x00, 0x13, 0x00, 0x13));
    RQ_RESPONSE(0x01, 0x03, 0xCD, 0x6B, 0x05);
}

void test_request_read_discrete_inputs(void)
{
    // inputs 197 to 218 (address 0xC4, 22 inputs): AC DB 35
    memset(rqInputs, 0, sizeof(rqInputs));
    static const uint8_t state[] = {0xAC, 0xDB, 0x35};
    rqSetBits(rqInputs, 0xC4 - 0xC0, state, 22);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x02, 0x00, 0xC4, 0x00, 0x16));
    RQ_RESPONSE(0x02, 0x03, 0xAC, 0xDB, 0x35);
}

void test_request_read_holding_registers(void)
{
    // registers 108 to 110 (address 0x6B): 022B 0000 0064
    rqHold[7] = 0x022B;
    rqHold[8] = 0x0000;
    rqHold[9] = 0x0064;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x03, 0x00, 0x6B, 0x00, 0x03));
    RQ_RESPONSE(0x03, 0x06, 0x02, 0x2B, 0x00, 0x00, 0x00, 0x64);
}

void test_request_read_input_registers(void)
{
    // input register 9 (address 8): 000A
    rqInputWords[8] = 0x000A;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x04, 0x00, 0x08, 0x00, 0x01));
    RQ_RESPONSE(0x04, 0x02, 0x00, 0x0A);
}

void test_request_write_single_coil(void)
{
    // coil 173 (address 0xAC) on; the response is the request
    memset(rqCoils, 0, sizeof(rqCoils));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x05, 0x00, 0xAC, 0xFF, 0x00));
    RQ_RESPONSE(0x05, 0x00, 0xAC, 0xFF, 0x00);
    TEST_ASSERT_TRUE(rqGetBit(rqCoils, 0xAC));
    TEST_ASSERT_FALSE(rqGetBit(rqCoils, 0xAB));
    TEST_ASSERT_FALSE(rqGetBit(rqCoils, 0xAD));
    // and off again
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x05, 0x00, 0xAC, 0x00, 0x00));
    RQ_RESPONSE(0x05, 0x00, 0xAC, 0x00, 0x00);
    TEST_ASSERT_FALSE(rqGetBit(rqCoils, 0xAC));
    // "All other values are illegal and will not affect the output"
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x05, 0x00, 0xAC, 0x00, 0x01);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x05, 0x00, 0xAC, 0xFF, 0xFF);
    TEST_ASSERT_FALSE(rqGetBit(rqCoils, 0xAC));
}

void test_request_write_single_register(void)
{
    // register 2 (address 1) = 0003; the response is the request
    rqLow[1] = 0;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x06, 0x00, 0x01, 0x00, 0x03));
    RQ_RESPONSE(0x06, 0x00, 0x01, 0x00, 0x03);
    TEST_ASSERT_EQUAL_HEX16(0x0003, rqLow[1]);
    // any value is a value: 0xFFFF
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x06, 0x00, 0x01, 0xFF, 0xFF));
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, rqLow[1]);
}

void test_request_write_multiple_coils(void)
{
    // 10 coils from coil 20 (address 0x13): CD 01
    memset(rqCoils, 0, sizeof(rqCoils));
    rqSetBit(rqCoils, 0x1D, true); // the coil after the ten stays as it is
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x0F, 0x00, 0x13, 0x00, 0x0A, 0x02, 0xCD, 0x01));
    RQ_RESPONSE(0x0F, 0x00, 0x13, 0x00, 0x0A);
    static const uint8_t expected[10] = {1, 0, 1, 1, 0, 0, 1, 1, 1, 0}; // CD, then 01, lowest bit first
    for (uint8_t i = 0; i < 10; i++)
        TEST_ASSERT_EQUAL_UINT8(expected[i], rqGetBit(rqCoils, 0x13 + i));
    TEST_ASSERT_FALSE(rqGetBit(rqCoils, 0x12));
    TEST_ASSERT_TRUE(rqGetBit(rqCoils, 0x1D));
}

void test_request_write_multiple_registers(void)
{
    // two registers from address 1: 000A 0102
    memset(rqLow, 0, sizeof(rqLow));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x10, 0x00, 0x01, 0x00, 0x02, 0x04, 0x00, 0x0A, 0x01, 0x02));
    RQ_RESPONSE(0x10, 0x00, 0x01, 0x00, 0x02);
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqLow[0]);
    TEST_ASSERT_EQUAL_HEX16(0x000A, rqLow[1]);
    TEST_ASSERT_EQUAL_HEX16(0x0102, rqLow[2]);
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqLow[3]);
}

// ---- function codes and tables -------------------------------------------------------------
void test_request_illegal_function(void)
{
    // codes that are not built
    RQ_REFUSED(MODBUS_ILLEGAL_FUNCTION, rqMap, 0x07, 0x00, 0x00, 0x00, 0x01);
    RQ_REFUSED(MODBUS_ILLEGAL_FUNCTION, rqMap, 0x00, 0x00, 0x00, 0x00, 0x01);
    RQ_REFUSED(MODBUS_ILLEGAL_FUNCTION, rqMap, 0x16, 0x00, 0x04, 0x00, 0xF2, 0x00, 0x25);
    RQ_REFUSED(MODBUS_ILLEGAL_FUNCTION, rqMap, 0x2B, 0x0E, 0x01, 0x00);
    RQ_REFUSED(MODBUS_ILLEGAL_FUNCTION, rqMap, 0x7F, 0x00);
    // a table the device does not have
    RQ_REFUSED(MODBUS_ILLEGAL_FUNCTION, rqReadOnlyMap, 0x02, 0x00, 0xC4, 0x00, 0x16);
    RQ_REFUSED(MODBUS_ILLEGAL_FUNCTION, rqReadOnlyMap, 0x04, 0x00, 0x08, 0x00, 0x01);
    // tables that are only read: reading works, the writing codes are not there
    rqLow[1] = 0x1234;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqReadOnlyMap, 0x03, 0x00, 0x01, 0x00, 0x01));
    RQ_RESPONSE(0x03, 0x02, 0x12, 0x34);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqReadOnlyMap, 0x01, 0x00, 0x00, 0x00, 0x01));
    RQ_REFUSED(MODBUS_ILLEGAL_FUNCTION, rqReadOnlyMap, 0x05, 0x00, 0xAC, 0xFF, 0x00);
    RQ_REFUSED(MODBUS_ILLEGAL_FUNCTION, rqReadOnlyMap, 0x0F, 0x00, 0x13, 0x00, 0x0A, 0x02, 0xCD, 0x01);
    RQ_REFUSED(MODBUS_ILLEGAL_FUNCTION, rqReadOnlyMap, 0x06, 0x00, 0x01, 0x00, 0x03);
    RQ_REFUSED(MODBUS_ILLEGAL_FUNCTION, rqReadOnlyMap, 0x10, 0x00, 0x01, 0x00, 0x01, 0x02, 0x00, 0x0A);
    TEST_ASSERT_EQUAL_HEX16(0x1234, rqLow[1]);
}

// ---- reading -------------------------------------------------------------------------------
void test_request_read_limits(void)
{
    // quantity 0 and one more than the largest: exception 03, before the address is looked at
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x03, 0x10, 0x00, 0x00, 0x00);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x03, 0x10, 0x00, 0x00, 0x7E); // 126
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x03, 0x55, 0x55, 0x00, 0x7E); // also where nothing is
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x04, 0x00, 0x00, 0x00, 0x00);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x04, 0x00, 0x00, 0xFF, 0xFF);
    // 0x8001 registers would be 2 bytes if the byte count were left to overflow
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x03, 0x00, 0x00, 0x80, 0x01);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x10, 0x00, 0x00, 0x80, 0x01, 0x02, 0x00, 0x0A);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x01, 0x00, 0x00, 0x00, 0x00);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x01, 0x00, 0x00, 0x07, 0xD1); // 2001
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x02, 0x00, 0xC0, 0x00, 0x00);
    // a request that is too short or too long
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x03, 0x10, 0x00, 0x00);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x03);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x03, 0x10, 0x00, 0x00, 0x01, 0x00);
#if MODBUS_PDU_SIZE == 253
    // the largest read of registers: 125, an answer of 252 bytes
    for (uint8_t i = 0; i < 125; i++)
        rqBig[i] = (uint16_t)(0x8000 + i);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x03, 0x10, 0x00, 0x00, 0x7D));
    TEST_ASSERT_EQUAL_UINT8(252, rqLength);
    TEST_ASSERT_EQUAL_HEX8(250, rqPdu[1]);
    TEST_ASSERT_EQUAL_HEX8(0x80, rqPdu[2]);
    TEST_ASSERT_EQUAL_HEX8(0x00, rqPdu[3]);
    TEST_ASSERT_EQUAL_HEX8(0x80, rqPdu[250]);
    TEST_ASSERT_EQUAL_HEX8(0x7C, rqPdu[251]);
    TEST_ASSERT_EQUAL_HEX8(0xEE, rqPdu[252]); // nothing is written behind the answer
    // the largest read of bits: 2000, across nine entries
    memset(rqCoils, 0, sizeof(rqCoils));
    rqSetBit(rqCoils, 0, true);
    rqSetBit(rqCoils, 247, true);
    rqSetBit(rqCoils, 248, true);
    rqSetBit(rqCoils, 1999, true);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x01, 0x00, 0x00, 0x07, 0xD0));
    TEST_ASSERT_EQUAL_UINT8(252, rqLength);
    TEST_ASSERT_EQUAL_HEX8(250, rqPdu[1]);
    TEST_ASSERT_EQUAL_HEX8(0x01, rqPdu[2]);
    TEST_ASSERT_EQUAL_HEX8(0x80, rqPdu[2 + 30]);
    TEST_ASSERT_EQUAL_HEX8(0x01, rqPdu[2 + 31]);
    TEST_ASSERT_EQUAL_HEX8(0x00, rqPdu[2 + 32]);
    TEST_ASSERT_EQUAL_HEX8(0x80, rqPdu[2 + 249]);
    // one coil past the end of the table
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_ADDRESS, rqMap, 0x01, 0x00, 0x01, 0x07, 0xD0);
#endif
}

void test_request_read_addresses(void)
{
    // a read may run across entries of different kinds: words, bytes, read-only words
    rqLow[3] = 0x0A0B;
    rqBytes[0] = 0x11;
    rqBytes[1] = 0x22;
    rqStatus[0] = 0x3344;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x03, 0x00, 0x03, 0x00, 0x04));
    RQ_RESPONSE(0x03, 0x08, 0x0A, 0x0B, 0x00, 0x11, 0x00, 0x22, 0x33, 0x44);
    // the first address missing, the last address missing, nothing there at all
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_ADDRESS, rqMap, 0x03, 0x00, 0x63, 0x00, 0x02);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_ADDRESS, rqMap, 0x03, 0x00, 0x73, 0x00, 0x02);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_ADDRESS, rqMap, 0x03, 0x55, 0x55, 0x00, 0x01);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_ADDRESS, rqMap, 0x02, 0x00, 0xBF, 0x00, 0x02);
    // the last address there is
    rqTop[0] = 0x0001;
    rqTop[1] = 0x0002;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x03, 0xFF, 0xFE, 0x00, 0x02));
    RQ_RESPONSE(0x03, 0x04, 0x00, 0x01, 0x00, 0x02);
    // a range that runs past it does not go on at address 0, although both ends are in the table
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_ADDRESS, rqMap, 0x03, 0xFF, 0xFF, 0x00, 0x02);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_ADDRESS, rqMap, 0x03, 0xFF, 0xFE, 0x00, 0x03);
}

// ---- writing -------------------------------------------------------------------------------
void test_request_write_limits(void)
{
    // quantity 0 and one more than the largest
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x10, 0x10, 0x00, 0x00, 0x00, 0x00);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x00);
    // the byte count does not match the quantity
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x10, 0x00, 0x01, 0x00, 0x02, 0x03, 0x00, 0x0A, 0x01, 0x02);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x0F, 0x00, 0x13, 0x00, 0x0A, 0x01, 0xCD, 0x01);
    // the data is shorter or longer than the byte count says
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x10, 0x00, 0x01, 0x00, 0x02, 0x04, 0x00, 0x0A, 0x01);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x10, 0x00, 0x01, 0x00, 0x02, 0x04, 0x00, 0x0A, 0x01, 0x02, 0x00);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x0F, 0x00, 0x13, 0x00, 0x0A, 0x02, 0xCD);
    // cut off before the byte count; a single write with something behind it
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x10, 0x00, 0x01, 0x00, 0x02);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x06, 0x00, 0x01, 0x00);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x06, 0x00, 0x01, 0x00, 0x03, 0x00);
#if MODBUS_PDU_SIZE == 253
    uint8_t request[253];
    // the largest write of registers: 123
    memset(rqBig, 0, sizeof(rqBig));
    memset(request, 0x5A, sizeof(request));
    request[0] = 0x10;
    request[1] = 0x10;
    request[2] = 0x00;
    request[3] = 0x00;
    request[4] = 123;
    request[5] = 246;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, rqSend(rqMap, request, 252));
    RQ_RESPONSE(0x10, 0x10, 0x00, 0x00, 0x7B);
    TEST_ASSERT_EQUAL_HEX16(0x5A5A, rqBig[0]);
    TEST_ASSERT_EQUAL_HEX16(0x5A5A, rqBig[122]);
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqBig[123]);
    // 124 is refused, though the table has the room
    request[4] = 124;
    request[5] = 248;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_VALUE, rqSend(rqMap, request, 253));
    // the largest write of bits: 1968
    memset(rqCoils, 0, sizeof(rqCoils));
    memset(request, 0xFF, sizeof(request));
    request[0] = 0x0F;
    request[1] = 0x00;
    request[2] = 0x08;
    request[3] = 0x07;
    request[4] = 0xB0;
    request[5] = 246;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, rqSend(rqMap, request, 252));
    RQ_RESPONSE(0x0F, 0x00, 0x08, 0x07, 0xB0);
    TEST_ASSERT_FALSE(rqGetBit(rqCoils, 7));
    TEST_ASSERT_TRUE(rqGetBit(rqCoils, 8));
    TEST_ASSERT_TRUE(rqGetBit(rqCoils, 8 + 1967));
    TEST_ASSERT_FALSE(rqGetBit(rqCoils, 8 + 1968));
    // 1969 bits need 247 bytes and are refused
    request[4] = 0xB1;
    request[5] = 247;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_VALUE, rqSend(rqMap, request, 253));
#endif
}

void test_request_write_checked_first(void)
{
    // a write that reaches a read-only register is refused whole: nothing is written
    memset(rqLow, 0, sizeof(rqLow));
    rqBytes[0] = 0;
    rqBytes[1] = 0;
    rqStatus[0] = 0x7777;
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_ADDRESS, rqMap, 0x10, 0x00, 0x03, 0x00, 0x04, 0x08,
               0x00, 0x01, 0x00, 0x02, 0x00, 0x03, 0x00, 0x04);
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqLow[3]);
    TEST_ASSERT_EQUAL_HEX8(0x00, rqBytes[0]);
    TEST_ASSERT_EQUAL_HEX8(0x00, rqBytes[1]);
    TEST_ASSERT_EQUAL_HEX16(0x7777, rqStatus[0]);
    // the same when the last address is not in the table
    rqHold[14] = 0x1111;
    rqHold[15] = 0x2222;
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_ADDRESS, rqMap, 0x10, 0x00, 0x72, 0x00, 0x03, 0x06,
               0x00, 0x01, 0x00, 0x02, 0x00, 0x03);
    TEST_ASSERT_EQUAL_HEX16(0x1111, rqHold[14]);
    TEST_ASSERT_EQUAL_HEX16(0x2222, rqHold[15]);
    // a single write to a read-only register
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_ADDRESS, rqMap, 0x06, 0x00, 0x06, 0x00, 0x01);
    TEST_ASSERT_EQUAL_HEX16(0x7777, rqStatus[0]);
    // a range that runs past the last address
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_ADDRESS, rqMap, 0x10, 0xFF, 0xFF, 0x00, 0x02, 0x04, 0x00, 0x01, 0x00, 0x02);
    // a write across entries that can all be written
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x10, 0x00, 0x03, 0x00, 0x03, 0x06,
                                               0x0A, 0x0B, 0x00, 0x11, 0x00, 0x22));
    RQ_RESPONSE(0x10, 0x00, 0x03, 0x00, 0x03);
    TEST_ASSERT_EQUAL_HEX16(0x0A0B, rqLow[3]);
    TEST_ASSERT_EQUAL_HEX8(0x11, rqBytes[0]);
    TEST_ASSERT_EQUAL_HEX8(0x22, rqBytes[1]);
}

void test_request_write_refused_by_handler(void)
{
    // A handler is not asked during the check. When it refuses a value while writing, the
    // request ends with its code and the items before it are written (documented).
    rqLow[3] = 0;
    rqBytes[0] = 0;
    rqBytes[1] = 0;
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x10, 0x00, 0x03, 0x00, 0x03, 0x06,
               0x0A, 0x0B, 0x01, 0x00, 0x00, 0x22); // 0x0100 does not fit in a byte
    TEST_ASSERT_EQUAL_HEX16(0x0A0B, rqLow[3]);       // written before the refusal
    TEST_ASSERT_EQUAL_HEX8(0x00, rqBytes[0]);
    TEST_ASSERT_EQUAL_HEX8(0x00, rqBytes[1]);        // not reached
    // a function entry: 1000 is taken, 1001 is not
    rqSetpoint = 0;
    rqLow[0] = 0;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x06, 0x20, 0x00, 0x03, 0xE8));
    TEST_ASSERT_EQUAL_UINT16(1000, rqSetpoint);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x06, 0x20, 0x00, 0x03, 0xE9);
    RQ_REFUSED(MODBUS_ILLEGAL_DATA_VALUE, rqMap, 0x10, 0x20, 0x00, 0x00, 0x02, 0x04, 0x03, 0xE9, 0x12, 0x34);
    TEST_ASSERT_EQUAL_UINT16(1000, rqSetpoint);
    TEST_ASSERT_EQUAL_HEX16(0x0000, rqLow[0]); // 0x2001, behind the refusal: not written
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, RQ_SEND(rqMap, 0x03, 0x20, 0x00, 0x00, 0x01));
    RQ_RESPONSE(0x03, 0x02, 0x03, 0xE8);
}

void run_request_tests(void)
{
    RUN_TEST(test_request_read_coils);
    RUN_TEST(test_request_read_discrete_inputs);
    RUN_TEST(test_request_read_holding_registers);
    RUN_TEST(test_request_read_input_registers);
    RUN_TEST(test_request_write_single_coil);
    RUN_TEST(test_request_write_single_register);
    RUN_TEST(test_request_write_multiple_coils);
    RUN_TEST(test_request_write_multiple_registers);
    RUN_TEST(test_request_illegal_function);
    RUN_TEST(test_request_read_limits);
    RUN_TEST(test_request_read_addresses);
    RUN_TEST(test_request_write_limits);
    RUN_TEST(test_request_write_checked_first);
    RUN_TEST(test_request_write_refused_by_handler);
}

#endif // MINMODBUS_REQUEST_TESTS_H
