// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Tests of the register map (src/modbus/ModbusMap.h). They run on the desktop (test_unit) and
// on a board (test_board): the handlers read flash, RAM and EEPROM, which only a board has for
// real. On a board the EEPROM bytes MAP_EEPROM_BASE to MAP_EEPROM_BASE + 7 are written and put
// back afterwards.
#ifndef MINMODBUS_MAP_TESTS_H
#define MINMODBUS_MAP_TESTS_H

#include <Arduino.h>
#include <unity.h>
#include <MinModbus.h>
#define MAP_EEPROM_BASE 16

// The EEPROM as the test sees it, beside the handlers: a byte read and a byte written.
#if defined(__AVR__) || defined(MINMODBUS_NATIVE)
#include <avr/eeprom.h>
#define MAP_TESTS_EEPROM 1
static uint8_t mapEepromByte(uint8_t i)
{
    return eeprom_read_byte((const uint8_t *)(uintptr_t)(MAP_EEPROM_BASE + i));
}
static void mapEepromPut(uint8_t i, uint8_t value)
{
    eeprom_update_byte((uint8_t *)(uintptr_t)(MAP_EEPROM_BASE + i), value);
}
#elif defined(ARDUINO_ARCH_ESP32)
#include <EEPROM.h>
#define MAP_TESTS_EEPROM 1
#define MAP_EEPROM_SIZE 64
static uint8_t mapEepromByte(uint8_t i)
{
    return EEPROM.read(MAP_EEPROM_BASE + i);
}
static void mapEepromPut(uint8_t i, uint8_t value)
{
    EEPROM.write(MAP_EEPROM_BASE + i, value);
}
#endif

static uint16_t mapWords[4];
static uint32_t mapCounter;
static uint8_t mapBytes[3];
static uint8_t mapBits[2];
static const uint16_t mapRom[] PROGMEM = {0x1234, 0xABCD};

// a function entry: item 0 is a setpoint of at most 1000, item 1 can only be read
static uint16_t mapSetpoint;
static uint8_t mapFunctionCalls;
static const void *mapFunctionArgument;
static uint8_t mapFunction(const void *argument, uint8_t index, uint16_t *value, bool write)
{
    mapFunctionCalls++;
    mapFunctionArgument = argument;
    if (index == 1)
    {
        if (write)
            return MODBUS_ILLEGAL_DATA_ADDRESS;
        *value = 0x5555;
        return MODBUS_OK;
    }
    if (!write)
    {
        *value = mapSetpoint;
        return MODBUS_OK;
    }
    if (*value > 1000)
        return MODBUS_ILLEGAL_DATA_VALUE;
    mapSetpoint = *value;
    return MODBUS_OK;
}

static const ModbusEntry mapHolding[] PROGMEM = {
    MODBUS_RAM_WORDS(0x0200, mapWords, 4),
    MODBUS_RAM_WORDS_SWAPPED(0x0300, &mapCounter, 2),
    MODBUS_RAM_BYTES(0x1000, mapBytes, 3),
    MODBUS_ROM_WORDS(0x0000, mapRom, 2),
    MODBUS_READONLY(MODBUS_RAM_WORDS(0x0210, mapWords, 2)),
#ifdef MAP_TESTS_EEPROM
    MODBUS_EEPROM_BYTES(0x0900, MAP_EEPROM_BASE, 4),
    MODBUS_EEPROM_WORDS(0x9000, MAP_EEPROM_BASE + 4, 2),
#endif
    MODBUS_FUNCTION(0xA000, mapFunction, 2),
    MODBUS_ENTRY(0xB000, 1, 0, mapFunction, &mapSetpoint),
    MODBUS_RAM_WORDS(0xFFFE, mapWords, 2),
};
static const uint8_t mapHoldingCount = sizeof(mapHolding) / sizeof(mapHolding[0]);

static const ModbusEntry mapCoils[] PROGMEM = {
    MODBUS_RAM_BITS(0x0000, mapBits, 12),
};

static uint8_t mapRead(uint16_t address, uint16_t *value)
{
    return modbusItem(mapHolding, mapHoldingCount, address, value, MODBUS_READ);
}
static uint8_t mapWrite(uint16_t address, uint16_t value)
{
    return modbusItem(mapHolding, mapHoldingCount, address, &value, MODBUS_WRITE);
}
static uint8_t mapCheck(uint16_t address)
{
    return modbusItem(mapHolding, mapHoldingCount, address, 0, MODBUS_CHECK_WRITE);
}

#ifdef __AVR__
void test_map_entry_size(void)
{
    TEST_ASSERT_EQUAL_UINT8(8, sizeof(ModbusEntry));
}
#endif

void test_map_lookup(void)
{
    uint16_t v = 0x7777;
    mapWords[0] = 0x0102;
    mapWords[1] = 0x0304;
    mapWords[3] = 0x0708;
    // first and last item of an entry, and the addresses just outside it
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, mapRead(0x01FF, &v));
    TEST_ASSERT_EQUAL_HEX16(0x7777, v); // untouched
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x0200, &v));
    TEST_ASSERT_EQUAL_HEX16(0x0102, v);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x0203, &v));
    TEST_ASSERT_EQUAL_HEX16(0x0708, v);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, mapRead(0x0204, &v));
    // a gap between entries
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, mapRead(0x0800, &v));
    // an entry may end at the last address there is; the address after it is 0, another entry
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0xFFFE, &v));
    TEST_ASSERT_EQUAL_HEX16(0x0102, v);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0xFFFF, &v));
    TEST_ASSERT_EQUAL_HEX16(0x0304, v);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x0000, &v));
    TEST_ASSERT_EQUAL_HEX16(0x1234, v);
    // the entry at the end of the address space does not reach round to address 0
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS,
                            modbusItem(&mapHolding[mapHoldingCount - 1], 1, 0x0000, &v, MODBUS_READ));
    // a table without entries
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, modbusItem(mapHolding, 0, 0x0200, &v, MODBUS_READ));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, modbusItem(0, 0, 0x0200, &v, MODBUS_READ));
}

void test_map_check_write(void)
{
    // exists and can be written
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapCheck(0x0200));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapCheck(0x0301));
    // not in the table
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, mapCheck(0x0204));
    // flash, and an entry made read-only: refused
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, mapCheck(0x0001));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, mapCheck(0x0210));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, mapCheck(0x0211));
    // the read-only entry is read as any other
    uint16_t v = 0;
    mapWords[1] = 0x4321;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x0211, &v));
    TEST_ASSERT_EQUAL_HEX16(0x4321, v);
    // a function entry passes the check without being called, also the item it will refuse
    mapFunctionCalls = 0;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapCheck(0xA000));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapCheck(0xA001));
    TEST_ASSERT_EQUAL_UINT8(0, mapFunctionCalls);
}

void test_map_ram_words(void)
{
    uint16_t v = 0;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x0202, 0xBEEF));
    TEST_ASSERT_EQUAL_HEX16(0xBEEF, mapWords[2]);
    mapWords[2] = 0xFFFF;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x0202, &v));
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, v);
}

void test_map_ram_words_swapped(void)
{
    // a 32-bit variable is served high word first
    uint16_t v = 0;
    mapCounter = 0x12345678UL;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x0300, &v));
    TEST_ASSERT_EQUAL_HEX16(0x1234, v);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x0301, &v));
    TEST_ASSERT_EQUAL_HEX16(0x5678, v);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x0300, 0xCAFE));
    TEST_ASSERT_EQUAL_HEX32(0xCAFE5678UL, mapCounter);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x0301, 0x0001));
    TEST_ASSERT_EQUAL_HEX32(0xCAFE0001UL, mapCounter);
}

void test_map_ram_bytes(void)
{
    uint16_t v = 0xFFFF;
    mapBytes[0] = 0x11;
    mapBytes[1] = 0x22;
    mapBytes[2] = 0xF3;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x1002, &v));
    TEST_ASSERT_EQUAL_HEX16(0x00F3, v); // the high byte of the register is 0
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x1001, 0x0044));
    TEST_ASSERT_EQUAL_HEX8(0x44, mapBytes[1]);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x1001, 0x00FF));
    TEST_ASSERT_EQUAL_HEX8(0xFF, mapBytes[1]);
    // a value that does not fit in a byte is refused and nothing is stored
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_VALUE, mapWrite(0x1001, 0x0100));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_VALUE, mapWrite(0x1001, 0x01FE));
    TEST_ASSERT_EQUAL_HEX8(0x11, mapBytes[0]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, mapBytes[1]);
    TEST_ASSERT_EQUAL_HEX8(0xF3, mapBytes[2]);
}

void test_map_ram_bits(void)
{
    uint16_t v = 7;
    mapBits[0] = 0x81; // bits 0 and 7
    mapBits[1] = 0x08; // bit 11
    static const uint8_t expected[12] = {1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1};
    for (uint8_t i = 0; i < 12; i++)
    {
        TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, modbusItem(mapCoils, 1, i, &v, MODBUS_READ));
        TEST_ASSERT_EQUAL_UINT16(expected[i], v);
    }
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, modbusItem(mapCoils, 1, 12, &v, MODBUS_READ));
    // setting and clearing one bit leaves the others
    v = 1;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, modbusItem(mapCoils, 1, 8, &v, MODBUS_WRITE));
    TEST_ASSERT_EQUAL_HEX8(0x09, mapBits[1]);
    v = 0;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, modbusItem(mapCoils, 1, 7, &v, MODBUS_WRITE));
    TEST_ASSERT_EQUAL_HEX8(0x01, mapBits[0]);
    TEST_ASSERT_EQUAL_HEX8(0x09, mapBits[1]);
    // any value but 0 sets the bit
    v = 0xFF00;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, modbusItem(mapCoils, 1, 1, &v, MODBUS_WRITE));
    TEST_ASSERT_EQUAL_HEX8(0x03, mapBits[0]);
}

void test_map_rom_words(void)
{
    uint16_t v = 0;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x0001, &v));
    TEST_ASSERT_EQUAL_HEX16(0xABCD, v);
    // the handler itself refuses a write, whatever the check said
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, mapWrite(0x0001, 0x0000));
}

#ifdef MAP_TESTS_EEPROM
void test_map_eeprom(void)
{
#ifdef ARDUINO_ARCH_ESP32
    TEST_ASSERT_TRUE(EEPROM.begin(MAP_EEPROM_SIZE));
#endif
    uint8_t saved[8];
    for (uint8_t i = 0; i < 8; i++)
        saved[i] = mapEepromByte(i);

    uint16_t v = 0xFFFF;
    // bytes: one register for each byte
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x0900, 0x00A1));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x0903, 0x00A4));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_VALUE, mapWrite(0x0903, 0x01A5)); // does not fit in a byte
    TEST_ASSERT_EQUAL_HEX8(0xA1, mapEepromByte(0));
    TEST_ASSERT_EQUAL_HEX8(0xA4, mapEepromByte(3));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x0903, &v));
    TEST_ASSERT_EQUAL_HEX16(0x00A4, v);
    // words: two bytes for each register, low byte first
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x9000, 0x1122));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x9001, 0x3344));
    TEST_ASSERT_EQUAL_HEX8(0x22, mapEepromByte(4));
    TEST_ASSERT_EQUAL_HEX8(0x11, mapEepromByte(5));
    TEST_ASSERT_EQUAL_HEX8(0x44, mapEepromByte(6));
    TEST_ASSERT_EQUAL_HEX8(0x33, mapEepromByte(7));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x9001, &v));
    TEST_ASSERT_EQUAL_HEX16(0x3344, v);
#ifdef MINMODBUS_NATIVE
    // writing the value that is there writes nothing (the desktop stand-in counts the bytes)
    unsigned long writes = nativeEepromWrites;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x9001, 0x3344));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x0900, 0x00A1));
    TEST_ASSERT_EQUAL_UINT32(writes, nativeEepromWrites);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0x9001, 0x3345)); // one byte differs
    TEST_ASSERT_EQUAL_UINT32(writes + 1, nativeEepromWrites);
#endif
#ifdef ARDUINO_ARCH_ESP32
    // the sketch commits: after that the values are in flash, and a new copy is read from it
    TEST_ASSERT_TRUE(EEPROM.commit());
    EEPROM.end();
    TEST_ASSERT_TRUE(EEPROM.begin(MAP_EEPROM_SIZE));
    TEST_ASSERT_EQUAL_HEX8(0xA1, mapEepromByte(0));
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0x9000, &v));
    TEST_ASSERT_EQUAL_HEX16(0x1122, v);
#endif

    for (uint8_t i = 0; i < 8; i++)
        mapEepromPut(i, saved[i]);
#ifdef ARDUINO_ARCH_ESP32
    TEST_ASSERT_TRUE(EEPROM.commit());
#endif
}
#endif

void test_map_function(void)
{
    uint16_t v = 0;
    mapSetpoint = 0;
    mapFunctionCalls = 0;
    // the handler gets the index inside the entry and a null argument
    mapFunctionArgument = &v;
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapWrite(0xA000, 1000));
    TEST_ASSERT_EQUAL_UINT16(1000, mapSetpoint);
    TEST_ASSERT_NULL(mapFunctionArgument);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0xA000, &v));
    TEST_ASSERT_EQUAL_UINT16(1000, v);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0xA001, &v));
    TEST_ASSERT_EQUAL_HEX16(0x5555, v);
    // what it returns is the result: a refused value, an item that cannot be written
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_VALUE, mapWrite(0xA000, 1001));
    TEST_ASSERT_EQUAL_UINT16(1000, mapSetpoint);
    TEST_ASSERT_EQUAL_UINT8(MODBUS_ILLEGAL_DATA_ADDRESS, mapWrite(0xA001, 0));
    TEST_ASSERT_EQUAL_UINT8(5, mapFunctionCalls);
    // MODBUS_ENTRY passes an argument on
    TEST_ASSERT_EQUAL_UINT8(MODBUS_OK, mapRead(0xB000, &v));
    TEST_ASSERT_EQUAL_PTR(&mapSetpoint, mapFunctionArgument);
}

void run_map_tests(void)
{
#ifdef __AVR__
    RUN_TEST(test_map_entry_size);
#endif
    RUN_TEST(test_map_lookup);
    RUN_TEST(test_map_check_write);
    RUN_TEST(test_map_ram_words);
    RUN_TEST(test_map_ram_words_swapped);
    RUN_TEST(test_map_ram_bytes);
    RUN_TEST(test_map_ram_bits);
    RUN_TEST(test_map_rom_words);
#ifdef MAP_TESTS_EEPROM
    RUN_TEST(test_map_eeprom);
#endif
    RUN_TEST(test_map_function);
}

#endif // MINMODBUS_MAP_TESTS_H
