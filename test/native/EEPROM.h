// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// EEPROM for the native tests: 1 KiB in RAM, all zero at start, the size of an
// Uno's EEPROM.
#ifndef MINMODBUS_NATIVE_EEPROM_H
#define MINMODBUS_NATIVE_EEPROM_H

#include <stdint.h>

class EEPROMClass
{
public:
    uint8_t read(int idx) { return data_[idx]; }
    void write(int idx, uint8_t val) { data_[idx] = val; }
    uint16_t length() { return sizeof(data_); }

private:
    uint8_t data_[1024] = {};
};

extern EEPROMClass EEPROM;

#endif // MINMODBUS_NATIVE_EEPROM_H
