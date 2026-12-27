// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// avr-libc EEPROM API for the native tests: the part the library uses. The EEPROM is an array
// in RAM (ArduinoStubs.cpp), 1 KiB as on an Uno, all zero at start; the same array is behind
// the EEPROM object of EEPROM.h. As in avr-libc the "pointer" is the EEPROM address, a word is
// stored low byte first, and update writes only a byte that differs. nativeEepromWrites counts
// the bytes written, so a test can see that.
#ifndef MINMODBUS_NATIVE_EEPROM_API_H
#define MINMODBUS_NATIVE_EEPROM_API_H

#include <stdint.h>

#define E2END 0x3FF

extern uint8_t nativeEeprom[E2END + 1];
extern unsigned long nativeEepromWrites;

static inline uint8_t eeprom_read_byte(const uint8_t *p)
{
    return nativeEeprom[(uintptr_t)p];
}

static inline void eeprom_update_byte(uint8_t *p, uint8_t value)
{
    if (nativeEeprom[(uintptr_t)p] != value)
    {
        nativeEeprom[(uintptr_t)p] = value;
        nativeEepromWrites++;
    }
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

#endif // MINMODBUS_NATIVE_EEPROM_API_H
