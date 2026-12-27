// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
#ifndef MINMODBUS_MODBUS_COMMON_H
#define MINMODBUS_MODBUS_COMMON_H

#include <Arduino.h>

/**
 * @file ModbusCommon.h
 * @brief The result codes of handlers and of the request code.
 *
 * Other than MODBUS_OK they are the exception codes of the Modbus Application Protocol
 * (V1.1b3, section 7) and go into the exception response as they are.
 */

/** Success: no exception. */
const uint8_t MODBUS_OK = 0;
/** Exception 01: the function code is not available in this device. */
const uint8_t MODBUS_ILLEGAL_FUNCTION = 1;
/** Exception 02: an address of the request is not in the table, or cannot be written. */
const uint8_t MODBUS_ILLEGAL_DATA_ADDRESS = 2;
/** Exception 03: a value in the request is not allowed, or the request is malformed. */
const uint8_t MODBUS_ILLEGAL_DATA_VALUE = 3;
/** Exception 04: the device failed while it was carrying out the request. */
const uint8_t MODBUS_SERVER_DEVICE_FAILURE = 4;

/**
 * Size of an endpoint's frame buffer in bytes: the largest frame it can receive or answer,
 * counted as an RTU frame (address, PDU, two CRC bytes). 256 is the largest frame of the
 * serial line specification. A device with little RAM can lower it with the build flag
 * `-DMODBUS_FRAME_SIZE=...`: a request that does not fit is not answered, and a read whose
 * answer would not fit gets exception 03. Reading or writing n registers needs
 * 9 + 2 * n bytes (73 for 32 registers).
 */
#ifndef MODBUS_FRAME_SIZE
#define MODBUS_FRAME_SIZE 256
#endif
#if MODBUS_FRAME_SIZE < 16 || MODBUS_FRAME_SIZE > 256
#error "MODBUS_FRAME_SIZE must be 16 to 256"
#endif

/**
 * Switches an RS-485 transceiver between receiving and sending. A sketch writes it and gives it
 * to poll() of an endpoint: it is called with true before an answer is sent and with false when
 * the last byte has left the port.
 *
 * @code
 * void direction(bool send) { digitalWrite(2, send); }
 * // or, without digitalWrite, on an AVR:
 * void direction(bool send) { if (send) PORTD |= _BV(2); else PORTD &= ~_BV(2); }
 * @endcode
 *
 * The sketch makes the pin an output itself. The library touches no pin, so a sketch without
 * RS-485 carries no pin code for it.
 */
typedef void (*ModbusDirection)(bool send);

/** The largest PDU (function code and data) that fits in a frame: 253 by default. */
#define MODBUS_PDU_SIZE (MODBUS_FRAME_SIZE - 3)

#endif //MINMODBUS_MODBUS_COMMON_H
