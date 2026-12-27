// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Map 2: map 1 with a second entry of 8 RAM words. The difference from map 1 is what one
// more entry costs.
#include <Arduino.h>
#include <MinModbus.h>

uint16_t settings[8];
uint16_t more[8];

const ModbusEntry holdingRegisters[] PROGMEM = {
    MODBUS_RAM_WORDS(0x0200, settings, 8),
    MODBUS_RAM_WORDS(0x2000, more, 8),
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
