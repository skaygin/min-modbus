// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// The EEPROM object for the native tests. Its memory is the array of avr/eeprom.h: 1 KiB in
// RAM, all zero at start, the size of an Uno's EEPROM.
#ifndef MINMODBUS_NATIVE_EEPROM_H
#define MINMODBUS_NATIVE_EEPROM_H

#include <stdint.h>
#include "avr/eeprom.h"

class EEPROMClass
{
public:
    uint8_t read(int idx) { return nativeEeprom[idx]; }
    void write(int idx, uint8_t val) { nativeEeprom[idx] = val; }
    uint16_t length() { return sizeof(nativeEeprom); }
};

extern EEPROMClass EEPROM;

#endif // MINMODBUS_NATIVE_EEPROM_H
