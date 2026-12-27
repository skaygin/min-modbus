// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Map 1 in RTU on an RS-485 line: the direction of the transceiver is switched by a function
// of the sketch, here by writing the port register. Against rtu1 this shows what RS-485 costs.
#include <Arduino.h>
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
ModbusRtu modbus(Serial, deviceMap, 1, frame, MODBUS_RTU_SILENCE(9600));

// bit 2 of port D: pin 2 on an Uno
static void direction(bool send)
{
    if (send)
        PORTD |= _BV(2);
    else
        PORTD &= ~_BV(2);
}

void setup()
{
    DDRD |= _BV(2);
    Serial.begin(9600, SERIAL_8E1);
}

void loop() { modbus.poll(direction); }
