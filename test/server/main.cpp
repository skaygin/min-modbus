// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// A Modbus ASCII server on a TCP socket, for the tests in test/pymodbus: the library on the
// desktop, answering a client that is not our own code. Built with `pio run -e server`.
//
//   program [port]      listens on 127.0.0.1; without a port it takes a free one.
//                       The first line it prints is "port <number>".
//
// It serves one client at a time, as unit address 1, until it is stopped.
//
// The device is map 4 of the footprint sketches (test/footprint/sketches/map4), with larger
// blocks added for the longest requests:
//
//   holding registers  0x0200  8 RAM words
//                      0x2000  8 RAM words
//                      0x1000  8 RAM bytes
//                      0x0300  a 32-bit variable, high word first
//                      0x0310  the same variable as it lies in memory
//                      0x0900  16 EEPROM bytes
//                      0x9000  4 EEPROM words
//                      0xA000  setpoint (0 to 1000), 0xA001 uptime (read-only): a function
//                      0x4000  200 RAM words
//   input registers    0x0000  3 constants: 0x1234, 0x0001, 0x0100
//                      0x0100  4 RAM words, the same variables as holding 0x0200 to 0x0203
//                      0x4000  the 200 RAM words of holding 0x4000
//   coils              0x0000  8 RAM bits
//                      0x5000  a function coil (the LED; here a variable)
//                      0x1000  2232 RAM bits
//   discrete inputs    0x0000  8 RAM bits, the same as coils 0x0000
//                      0x1000  the 2232 bits of coils 0x1000
//
// The input tables show the variables of the tables that can be written, so a test can check
// function codes 02 and 04 with values it has written itself.
#include <stdio.h>
#include <Arduino.h>
#include <MinModbus.h>
#include "SocketStream.h"

static uint16_t settings[8];
static uint16_t more[8];
static uint8_t levels[8];
static uint32_t counter;
static uint16_t setpoint;
static const uint16_t identity[3] PROGMEM = {0x1234, 0x0001, 0x0100};
static uint8_t outputs[1];
static bool led;
static uint16_t bigWords[200];
// 9 entries of 248 bits (31 bytes) each: an entry holds at most 255 items
static uint8_t bigBits[9 * 31];

static uint8_t setpointHandler(const void *, uint8_t index, uint16_t *value, bool write)
{
    if (index == 1)
    {
        if (write)
            return MODBUS_ILLEGAL_DATA_ADDRESS;
        *value = (uint16_t)(millis() >> 10);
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
        led = *value != 0;
    else
        *value = led;
    return MODBUS_OK;
}

#define BIG_BITS(k) MODBUS_RAM_BITS(0x1000 + 248 * (k), bigBits + 31 * (k), 248)
#define ALL_BIG_BITS BIG_BITS(0), BIG_BITS(1), BIG_BITS(2), BIG_BITS(3), BIG_BITS(4), \
                     BIG_BITS(5), BIG_BITS(6), BIG_BITS(7), BIG_BITS(8)

static const ModbusEntry coils[] PROGMEM = {
    MODBUS_RAM_BITS(0x0000, outputs, 8),
    MODBUS_FUNCTION(0x5000, ledHandler, 1),
    ALL_BIG_BITS,
};

static const ModbusEntry discreteInputs[] PROGMEM = {
    MODBUS_RAM_BITS(0x0000, outputs, 8),
    ALL_BIG_BITS,
};

static const ModbusEntry inputRegisters[] PROGMEM = {
    MODBUS_ROM_WORDS(0x0000, identity, 3),
    MODBUS_RAM_WORDS(0x0100, settings, 4),
    MODBUS_RAM_WORDS(0x4000, bigWords, 200),
};

static const ModbusEntry holdingRegisters[] PROGMEM = {
    MODBUS_RAM_WORDS(0x0200, settings, 8),
    MODBUS_RAM_WORDS(0x2000, more, 8),
    MODBUS_RAM_BYTES(0x1000, levels, 8),
    MODBUS_RAM_WORDS_SWAPPED(0x0300, &counter, 2),
    MODBUS_RAM_WORDS(0x0310, &counter, 2),
    MODBUS_EEPROM_BYTES(0x0900, 0, 16),
    MODBUS_EEPROM_WORDS(0x9000, 16, 4),
    MODBUS_FUNCTION(0xA000, setpointHandler, 2),
    MODBUS_RAM_WORDS(0x4000, bigWords, 200),
};

static const ModbusMap deviceMap PROGMEM = {
    MODBUS_COILS(coils),
    MODBUS_DISCRETE_INPUTS(discreteInputs),
    MODBUS_INPUT_REGISTERS(inputRegisters),
    MODBUS_HOLDING_REGISTERS(holdingRegisters),
};

static SocketStream line;
static uint8_t frame[MODBUS_FRAME_SIZE];
static ModbusAscii modbus(line, deviceMap, 1, frame);

int main(int argc, char **argv)
{
    uint16_t port = line.listen(argc > 1 ? (uint16_t)atoi(argv[1]) : 0);
    if (port == 0)
    {
        fprintf(stderr, "cannot listen\n");
        return 1;
    }
    printf("port %u\n", (unsigned)port);
    fflush(stdout);

    while (line.accept())
    {
        while (line.connected())
        {
            modbus.poll();
            line.send();
            line.wait(100);
        }
    }
    return 1;
}
