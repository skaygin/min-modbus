// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Map 3: holding registers only, with every kind of entry: RAM words, RAM bytes, a 32-bit
// variable high word first, EEPROM bytes and words, and a function entry of two registers.
#include <Arduino.h>
#include <MinModbus.h>

uint16_t settings[8];
uint16_t more[8];
uint8_t levels[8];
uint32_t counter;
static uint16_t setpoint;

// register 0: a setpoint of 0 to 1000; register 1: the uptime in units of 1.024 s, read-only
static uint8_t setpointHandler(const void *, uint8_t index, uint16_t *value, bool write)
{
    if (index == 1)
    {
        if (write)
            return MODBUS_ILLEGAL_DATA_ADDRESS;
        *value = millis() >> 10;
        return MODBUS_OK;
    }
    if (!write)
    {
        *value = setpoint;
        return MODBUS_OK;
    }
    if (*value > 1000)
        return MODBUS_ILLEGAL_DATA_VALUE;
    setpoint = *value;
    return MODBUS_OK;
}

const ModbusEntry holdingRegisters[] PROGMEM = {
    MODBUS_RAM_WORDS(0x0200, settings, 8),
    MODBUS_RAM_WORDS(0x2000, more, 8),
    MODBUS_RAM_BYTES(0x1000, levels, 8),
    MODBUS_RAM_WORDS_SWAPPED(0x0300, &counter, 2),
    MODBUS_EEPROM_BYTES(0x0900, 0, 16),
    MODBUS_EEPROM_WORDS(0x9000, 16, 4),
    MODBUS_FUNCTION(0xA000, setpointHandler, 2),
};

const ModbusMap deviceMap PROGMEM = {
    MODBUS_NO_TABLE,
    MODBUS_NO_TABLE,
    MODBUS_NO_TABLE,
    MODBUS_HOLDING_REGISTERS(holdingRegisters),
};

uint8_t frame[MODBUS_FRAME_SIZE];
ModbusAscii modbus(Serial, deviceMap, 1, frame);

void setup() { Serial.begin(9600, SERIAL_7E1); }
void loop() { modbus.poll(); }
