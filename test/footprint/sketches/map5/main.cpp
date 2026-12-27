// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Map 5: a device that is only read. Input registers alone: 3 constants in flash and 4 RAM
// words. No write code and no bit code is linked.
#include <Arduino.h>
#include <MinModbus.h>

const uint16_t identity[3] PROGMEM = {0x1234, 0x0001, 0x0100};
uint16_t status[4];

const ModbusEntry inputRegisters[] PROGMEM = {
    MODBUS_ROM_WORDS(0x0000, identity, 3),
    MODBUS_RAM_WORDS(0x0100, status, 4),
};

const ModbusMap deviceMap PROGMEM = {
    MODBUS_NO_TABLE,
    MODBUS_NO_TABLE,
    MODBUS_INPUT_REGISTERS(inputRegisters),
    MODBUS_NO_TABLE,
};

uint8_t frame[MODBUS_FRAME_SIZE];
ModbusAscii modbus(Serial, deviceMap, 1, frame);

void setup() { Serial.begin(9600, SERIAL_7E1); }
void loop() { modbus.poll(); }
