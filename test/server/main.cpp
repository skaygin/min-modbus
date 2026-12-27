// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// A Modbus server on a TCP socket, for the tests in test/pymodbus: the library on the desktop,
// answering a client that is not our own code. Built with `pio run -e server`.
//
//   program [ascii|rtu] [port]
//
// It listens on 127.0.0.1; without a port it takes a free one. The first line it prints is
// "port <number>". It serves one client at a time, as unit address 1, in Modbus ASCII or, when
// asked, Modbus RTU framing, until it is stopped. The device is described in DeviceMap.h.
//
// In RTU framing a frame ends after 50 ms of silence: far longer than a serial line needs, so
// that the pauses a test makes on purpose are not lost in the timing of a desktop computer.
#include <stdio.h>
#include <string.h>
#include <Arduino.h>
#include <MinModbus.h>
#include "SocketStream.h"
#include "DeviceMap.h"

static SocketStream line;
// as in a sketch that offers both: one frame buffer, and only one endpoint is polled
static uint8_t frame[MODBUS_FRAME_SIZE];
static ModbusAscii ascii(line, deviceMap, 1, frame);
static ModbusRtu rtu(line, deviceMap, 1, frame, 50000);

int main(int argc, char **argv)
{
    bool useRtu = false;
    int argument = 1;
    if (argc > argument && (strcmp(argv[argument], "rtu") == 0 || strcmp(argv[argument], "ascii") == 0))
        useRtu = argv[argument++][0] == 'r';
    uint16_t port = line.listen(argc > argument ? (uint16_t)atoi(argv[argument]) : 0);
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
            if (useRtu)
                rtu.poll();
            else
                ascii.poll();
            line.send();
            // RTU has to look at the clock while nothing arrives
            line.wait(useRtu ? 1 : 100);
        }
    }
    return 1;
}
