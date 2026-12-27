// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// The device of the pymodbus tests on a board: the map of test/server/DeviceMap.h served on
// Serial, so that pymodbus on a computer can drive a real serial port (test/pymodbus/README.md).
// It needs a board with the RAM of a Mega.
//
//   pio run -e mega_rtu -t upload       Modbus RTU, 19200 baud, 8 data bits, even parity
//   pio run -e mega_ascii -t upload     Modbus ASCII, 19200 baud, 7 data bits, even parity
//   pio run -e esp32_rtu -t upload      the same on a classic ESP32; also -e esp32_ascii
//
// Unit address 1. The tests leave the EEPROM alone when they run against a board.
#include <Arduino.h>
#include <MinModbus.h>
#ifdef ARDUINO_ARCH_ESP32
#include <EEPROM.h>
#endif
#include "../server/DeviceMap.h"

#ifndef DEVICE_BAUD
#define DEVICE_BAUD 19200
#endif

static uint8_t frame[MODBUS_FRAME_SIZE];
#ifdef DEVICE_ASCII
static ModbusAscii modbus(Serial, deviceMap, 1, frame);
#define DEVICE_FORMAT SERIAL_7E1
#else
static ModbusRtu modbus(Serial, deviceMap, 1, frame, MODBUS_RTU_SILENCE(DEVICE_BAUD));
#define DEVICE_FORMAT SERIAL_8E1
#endif

void setup()
{
#ifdef LED_BUILTIN
    pinMode(LED_BUILTIN, OUTPUT);
#endif
#ifdef ARDUINO_ARCH_ESP32
    EEPROM.begin(32); // the map has EEPROM bytes 0 to 23
#endif
    Serial.begin(DEVICE_BAUD, DEVICE_FORMAT);
}

void loop()
{
#ifdef ARDUINO_ARCH_ESP32
    // the EEPROM is a copy in RAM there: what a request wrote goes to flash here
    if (modbus.poll())
        EEPROM.commit();
#else
    modbus.poll();
#endif
}
