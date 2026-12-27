// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
#ifndef MINMODBUS_H
#define MINMODBUS_H

/**
 * @file MinModbus.h
 * @brief Public header of MinModbus. The library is being written.
 *
 * So far it has the register map, the code that answers a request PDU, and the ASCII and RTU
 * endpoints on a Stream; no TCP endpoint yet. The 2016 code it grows from is kept in legacy/
 * until it is replaced.
 */

#include "modbus/ModbusVersion.h"
#include "modbus/ModbusCommon.h"
#include "modbus/ModbusMap.h"
#include "modbus/ModbusRequest.h"
#include "modbus/ModbusAscii.h"
#include "modbus/ModbusRtu.h"

#endif //MINMODBUS_H
