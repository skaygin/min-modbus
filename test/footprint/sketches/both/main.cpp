// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Map 1 served in RTU or in ASCII, whichever a byte in EEPROM says: both endpoints on the same
// port with one frame buffer between them. Against map1 and rtu1 this shows what the second
// framing costs.
#include <Arduino.h>
#include <EEPROM.h>
#include <MinModbus.h>

uint16_t settings[8];

const ModbusEntry holdingRegisters[] PROGMEM = {
    MODBUS_RAM_WORDS(0x0200, settings, 8),
};

const ModbusMap deviceMap PROGMEM = {
    MODBUS_NO_TABLE,
    MODBUS_NO_TABLE,
    MODBUS_NO_TABLE,
    MODBUS_HOLDING_REGISTERS(holdingRegisters),
};

uint8_t frame[MODBUS_FRAME_SIZE];
ModbusAscii ascii(Serial, deviceMap, 1, frame);
ModbusRtu rtu(Serial, deviceMap, 1, frame, MODBUS_RTU_SILENCE(9600));
bool useAscii;

void setup()
{
    useAscii = EEPROM.read(0) == 1;
    Serial.begin(9600, useAscii ? SERIAL_7E1 : SERIAL_8E1);
}

void loop()
{
    if (useAscii)
        ascii.poll();
    else
        rtu.poll();
}
