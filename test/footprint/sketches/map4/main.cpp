// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Map 4: all four tables. The holding registers of map 3, input registers (3 constants in
// flash, 4 RAM words), coils (8 RAM bits and one function coil that drives the LED) and
// discrete inputs (8 RAM bits).
#include <Arduino.h>
#include <MinModbus.h>

uint16_t settings[8];
uint16_t more[8];
uint8_t levels[8];
uint32_t counter;
static uint16_t setpoint;
const uint16_t identity[3] PROGMEM = {0x1234, 0x0001, 0x0100};
uint16_t status[4];
uint8_t outputs[1];
uint8_t inputs[1];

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

static uint8_t ledHandler(const void *, uint8_t, uint16_t *value, bool write)
{
    if (write)
        digitalWrite(LED_BUILTIN, *value);
    else
        *value = digitalRead(LED_BUILTIN);
    return MODBUS_OK;
}

const ModbusEntry coils[] PROGMEM = {
    MODBUS_RAM_BITS(0x0000, outputs, 8),
    MODBUS_FUNCTION(0x5000, ledHandler, 1),
};

const ModbusEntry discreteInputs[] PROGMEM = {
    MODBUS_RAM_BITS(0x0000, inputs, 8),
};

const ModbusEntry inputRegisters[] PROGMEM = {
    MODBUS_ROM_WORDS(0x0000, identity, 3),
    MODBUS_RAM_WORDS(0x0100, status, 4),
};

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
    MODBUS_COILS(coils),
    MODBUS_DISCRETE_INPUTS(discreteInputs),
    MODBUS_INPUT_REGISTERS(inputRegisters),
    MODBUS_HOLDING_REGISTERS(holdingRegisters),
};

uint8_t frame[MODBUS_FRAME_SIZE];
ModbusAscii modbus(Serial, deviceMap, 1, frame);

void setup()
{
    Serial.begin(9600, SERIAL_7E1);
    pinMode(LED_BUILTIN, OUTPUT);
}
void loop() { modbus.poll(); }
