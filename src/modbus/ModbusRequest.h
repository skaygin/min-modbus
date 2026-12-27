// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
#ifndef MINMODBUS_MODBUS_REQUEST_H
#define MINMODBUS_MODBUS_REQUEST_H

#include <Arduino.h>
#include "ModbusCommon.h"
#include "ModbusMap.h"

/**
 * @file ModbusRequest.h
 * @brief The map of a device (its four tables) and the code that answers a request PDU.
 *
 * A device has up to four tables. The sketch puts them into one ModbusMap in flash, always in
 * this order:
 *
 * @code
 * const ModbusMap deviceMap PROGMEM = {
 *     MODBUS_COILS(coils),
 *     MODBUS_NO_TABLE, // no discrete inputs
 *     MODBUS_INPUT_REGISTERS(inputRegisters),
 *     MODBUS_HOLDING_REGISTERS(holdingRegisters),
 * };
 * @endcode
 *
 * Each table names the request code it needs, so a device without coils and discrete inputs
 * does not carry the bit code, and a table that is only read does not carry the write code.
 * Function codes: 01 and 05, 15 (coils), 02 (discrete inputs), 04 (input registers), 03 and
 * 06, 16 (holding registers). A code whose table is missing is answered with exception 01.
 */

/**
 * Answers the requests of one kind (read or write, bits or words) for a table.
 * The four below are the library's; a sketch names them through the table macros.
 */
typedef uint8_t (*ModbusRequestFunction)(const ModbusEntry *entries, uint8_t count, uint8_t *pdu, uint8_t *length);

/** Function codes 01 and 02. */
uint8_t modbusReadBits(const ModbusEntry *entries, uint8_t count, uint8_t *pdu, uint8_t *length);
/** Function codes 05 and 15. */
uint8_t modbusWriteBits(const ModbusEntry *entries, uint8_t count, uint8_t *pdu, uint8_t *length);
/** Function codes 03 and 04. */
uint8_t modbusReadWords(const ModbusEntry *entries, uint8_t count, uint8_t *pdu, uint8_t *length);
/** Function codes 06 and 16. */
uint8_t modbusWriteWords(const ModbusEntry *entries, uint8_t count, uint8_t *pdu, uint8_t *length);

/** One table of a device: its entries and the request code that serves it. 7 bytes of flash on AVR. */
struct ModbusTable
{
    const ModbusEntry *entries;  /**< array in flash */
    uint8_t count;               /**< number of entries */
    ModbusRequestFunction read;  /**< null: the table is not there */
    ModbusRequestFunction write; /**< null: the table cannot be written */
};

/** The four tables of a device, in flash. Written with the table macros below, in this order. */
struct ModbusMap
{
    ModbusTable coils;
    ModbusTable discreteInputs;
    ModbusTable inputRegisters;
    ModbusTable holdingRegisters;
};

/** Number of entries of an entry array. */
#define MODBUS_ENTRY_COUNT(entries) (sizeof(entries) / sizeof((entries)[0]))

/** A table the device does not have. Its function codes are answered with exception 01. */
#define MODBUS_NO_TABLE \
    {0, 0, 0, 0}
/** The coils: `entries` is an array of ModbusEntry. Function codes 01, 05 and 15. */
#define MODBUS_COILS(entries) \
    {(entries), MODBUS_ENTRY_COUNT(entries), modbusReadBits, modbusWriteBits}
/** Coils that are only read: function code 01; 05 and 15 are answered with exception 01. */
#define MODBUS_COILS_READONLY(entries) \
    {(entries), MODBUS_ENTRY_COUNT(entries), modbusReadBits, 0}
/** The discrete inputs. Function code 02. */
#define MODBUS_DISCRETE_INPUTS(entries) \
    {(entries), MODBUS_ENTRY_COUNT(entries), modbusReadBits, 0}
/** The input registers. Function code 04. */
#define MODBUS_INPUT_REGISTERS(entries) \
    {(entries), MODBUS_ENTRY_COUNT(entries), modbusReadWords, 0}
/** The holding registers. Function codes 03, 06 and 16. */
#define MODBUS_HOLDING_REGISTERS(entries) \
    {(entries), MODBUS_ENTRY_COUNT(entries), modbusReadWords, modbusWriteWords}
/** Holding registers that are only read: function code 03; 06 and 16 are answered with exception 01. */
#define MODBUS_HOLDING_REGISTERS_READONLY(entries) \
    {(entries), MODBUS_ENTRY_COUNT(entries), modbusReadWords, 0}

/**
 * Carries out one request and writes the response in its place. Used by the endpoints.
 *
 * A request that writes several items is checked as a whole first: if an address is missing or
 * read-only, nothing is written. A handler that refuses a value while writing (a function
 * entry, a byte entry given a value above 255) ends the request with its exception code; the
 * items before it are written by then.
 *
 * @param map    the device's tables, in flash
 * @param pdu    the request PDU (function code and data) in a buffer of MODBUS_PDU_SIZE bytes;
 *               on return the response PDU, which for an exception is two bytes
 * @param length length of the request, at least 1; on return length of the response
 * @return MODBUS_OK, or the exception code that is also in the response
 */
uint8_t modbusRequest(const ModbusMap *map, uint8_t *pdu, uint8_t *length);

#endif //MINMODBUS_MODBUS_REQUEST_H
