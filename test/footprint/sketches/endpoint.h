// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// The endpoint of the map sketches: Modbus ASCII, or with the build flag FOOTPRINT_RTU Modbus
// RTU, so that each map is measured with both. Included after the sketch has defined
// `deviceMap`.
#ifndef FOOTPRINT_ENDPOINT_H
#define FOOTPRINT_ENDPOINT_H

uint8_t frame[MODBUS_FRAME_SIZE];

#ifdef FOOTPRINT_RTU
ModbusRtu modbus(Serial, deviceMap, 1, frame, MODBUS_RTU_SILENCE(9600));
#define SERIAL_FORMAT SERIAL_8E1
#else
ModbusAscii modbus(Serial, deviceMap, 1, frame);
#define SERIAL_FORMAT SERIAL_7E1
#endif

#endif // FOOTPRINT_ENDPOINT_H
