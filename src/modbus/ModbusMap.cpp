// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
#include "ModbusMap.h"

#if defined(__AVR__) || defined(MINMODBUS_NATIVE)
#include <avr/eeprom.h>
#elif defined(ARDUINO_ARCH_ESP32)
#include <EEPROM.h>
// The EEPROM of ESP32 is a copy in RAM of a block in flash. These give it the names of avr-libc,
// so that the handlers below are the same code: the "pointer" is the EEPROM address, a word is
// stored low byte first, and EEPROM.write() marks the copy as changed only if the byte differs.
// Nothing is committed here; the sketch does that (ModbusMap.h).
static inline uint8_t eeprom_read_byte(const uint8_t *p)
{
    return EEPROM.read((int)(uintptr_t)p);
}
static inline void eeprom_update_byte(uint8_t *p, uint8_t value)
{
    EEPROM.write((int)(uintptr_t)p, value);
}
static inline uint16_t eeprom_read_word(const uint16_t *p)
{
    const uint8_t *b = (const uint8_t *)p;
    return (uint16_t)(eeprom_read_byte(b) | (eeprom_read_byte(b + 1) << 8));
}
static inline void eeprom_update_word(uint16_t *p, uint16_t value)
{
    uint8_t *b = (uint8_t *)p;
    eeprom_update_byte(b, (uint8_t)value);
    eeprom_update_byte(b + 1, (uint8_t)(value >> 8));
}
#endif

// This is the small way and not the fast one: the table is searched for every item
// (docs/DECISIONS.md, "An address is looked up by itself").
uint8_t modbusItem(const ModbusEntry *entries, uint8_t count, uint16_t address, uint16_t *value, ModbusOperation operation)
{
    for (; count; count--, entries++)
    {
        // an address below the start wraps to a large number, so one comparison does both ends
        uint16_t index = address - pgm_read_word(&entries->start);
        if (index < pgm_read_byte(&entries->count))
        {
            if (operation == MODBUS_CHECK_WRITE)
                return (pgm_read_byte(&entries->flags) & MODBUS_ENTRY_READONLY) ? MODBUS_ILLEGAL_DATA_ADDRESS : MODBUS_OK;
            ModbusHandler handler = (ModbusHandler)pgm_read_ptr(&entries->handler);
            return handler(pgm_read_ptr(&entries->argument.pointer), (uint8_t)index, value, operation == MODBUS_WRITE);
        }
    }
    return MODBUS_ILLEGAL_DATA_ADDRESS;
}

uint8_t modbusRomWords(const void *argument, uint8_t index, uint16_t *value, bool write)
{
    if (write)
        return MODBUS_ILLEGAL_DATA_ADDRESS;
    *value = pgm_read_word((const uint16_t *)argument + index);
    return MODBUS_OK;
}

uint8_t modbusRamWords(const void *argument, uint8_t index, uint16_t *value, bool write)
{
    uint16_t *p = (uint16_t *)argument + index;
    if (write)
        *p = *value;
    else
        *value = *p;
    return MODBUS_OK;
}

uint8_t modbusRamWordsSwapped(const void *argument, uint8_t index, uint16_t *value, bool write)
{
    return modbusRamWords(argument, index ^ 1, value, write);
}

uint8_t modbusRamBytes(const void *argument, uint8_t index, uint16_t *value, bool write)
{
    uint8_t *p = (uint8_t *)argument + index;
    if (!write)
        *value = *p;
    else if (*value > 0xFF)
        return MODBUS_ILLEGAL_DATA_VALUE;
    else
        *p = (uint8_t)*value;
    return MODBUS_OK;
}

uint8_t modbusRamBits(const void *argument, uint8_t index, uint16_t *value, bool write)
{
    uint8_t *p = (uint8_t *)argument + (index >> 3);
    uint8_t mask = (uint8_t)(1 << (index & 7));
    if (!write)
        *value = (*p & mask) != 0;
    else if (*value)
        *p |= mask;
    else
        *p &= (uint8_t)~mask;
    return MODBUS_OK;
}

#if defined(__AVR__) || defined(MINMODBUS_NATIVE) || defined(ARDUINO_ARCH_ESP32)
// The argument is the EEPROM address of the entry's first item, carried in a pointer.
uint8_t modbusEepromWords(const void *argument, uint8_t index, uint16_t *value, bool write)
{
    uint16_t *p = (uint16_t *)argument + index;
    if (write)
        eeprom_update_word(p, *value);
    else
        *value = eeprom_read_word(p);
    return MODBUS_OK;
}

uint8_t modbusEepromBytes(const void *argument, uint8_t index, uint16_t *value, bool write)
{
    uint8_t *p = (uint8_t *)argument + index;
    if (!write)
        *value = eeprom_read_byte(p);
    else if (*value > 0xFF)
        return MODBUS_ILLEGAL_DATA_VALUE;
    else
        eeprom_update_byte(p, (uint8_t)*value);
    return MODBUS_OK;
}
#endif
