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

#endif //MINMODBUS_MODBUS_COMMON_H
