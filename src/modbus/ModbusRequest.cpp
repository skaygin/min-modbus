// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
#include "ModbusRequest.h"
#include <string.h>

// The limits and the order of the checks are those of the Application Protocol V1.1b3
// (section 4.5 and the diagram of each function code): the quantity and the byte count first
// (exception 03), then the addresses (02), then the work itself.

static inline uint16_t get16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

// Checks, reads or writes `quantity` items from `address`, one lookup for each. `data` holds
// the values as they are in a PDU: two bytes for a word, high byte first; eight bits in a byte,
// the first item in the lowest bit. A read of bits only sets bits: the caller clears the bytes.
// Not inlined: the request functions that a sketch links share this one copy.
static uint8_t items(const ModbusEntry *entries, uint8_t count, bool bits, uint16_t address, uint16_t quantity,
                     uint8_t *data, ModbusOperation operation) __attribute__((noinline));
static uint8_t items(const ModbusEntry *entries, uint8_t count, bool bits, uint16_t address, uint16_t quantity,
                     uint8_t *data, ModbusOperation operation)
{
    for (uint16_t i = 0; i < quantity; i++)
    {
        uint8_t *p = data + (bits ? i >> 3 : i * 2);
        uint8_t mask = (uint8_t)(1 << (i & 7));
        uint16_t value = 0;
        if (operation == MODBUS_WRITE)
            value = bits ? (*p & mask) != 0 : get16(p);
        uint8_t result = modbusItem(entries, count, (uint16_t)(address + i), &value, operation);
        if (result != MODBUS_OK)
            return result;
        if (operation == MODBUS_READ)
        {
            if (!bits)
            {
                p[0] = (uint8_t)(value >> 8);
                p[1] = (uint8_t)value;
            }
            else if (value)
                *p |= mask;
        }
    }
    return MODBUS_OK;
}

// One body for the four request functions. `bits` and `write` are constants in each of them,
// so the compiler keeps only that function's part: a sketch pays for the kinds it names.
static inline __attribute__((always_inline)) uint8_t request(const ModbusEntry *entries, uint8_t count, uint8_t *pdu,
                                                             uint8_t *length, bool bits, bool write)
{
    if (*length < 5)
        return MODBUS_ILLEGAL_DATA_VALUE;
    uint16_t address = get16(pdu + 1);
    uint16_t quantity = get16(pdu + 3); // for 05 and 06 this is the value
    uint16_t bytes = bits ? (uint16_t)((quantity + 7) >> 3) : (uint16_t)(quantity * 2);
    bool wraps = (uint16_t)(address + quantity - 1) < address; // runs past address 0xFFFF
    uint8_t result;
    if (!write)
    {
        // 01, 02: 1 to 2000 bits; 03, 04: 1 to 125 registers; and the answer has to fit
        if (*length != 5 || quantity < 1 || quantity > (bits ? 2000 : 125) || bytes > MODBUS_PDU_SIZE - 2)
            return MODBUS_ILLEGAL_DATA_VALUE;
        if (wraps)
            return MODBUS_ILLEGAL_DATA_ADDRESS;
        if (bits)
            memset(pdu + 2, 0, bytes);
        result = items(entries, count, bits, address, quantity, pdu + 2, MODBUS_READ);
        if (result != MODBUS_OK)
            return result;
        pdu[1] = (uint8_t)bytes;
        *length = (uint8_t)(2 + bytes);
        return MODBUS_OK;
    }
    uint8_t *data = pdu + 3;
    uint8_t one;
    if (pdu[0] < 15)
    {
        // 05, 06: one item; the response is the request
        if (*length != 5)
            return MODBUS_ILLEGAL_DATA_VALUE;
        if (bits)
        {
            // 05: only 0xFF00 (on) and 0x0000 (off)
            if (quantity != 0xFF00 && quantity != 0)
                return MODBUS_ILLEGAL_DATA_VALUE;
            one = quantity != 0;
            data = &one;
        }
        quantity = 1;
    }
    else
    {
        // 15: 1 to 1968 bits; 16: 1 to 123 registers; the byte count and the length must agree
        if (*length < 6 || quantity < 1 || quantity > (bits ? 1968 : 123) || pdu[5] != bytes || *length != 6 + bytes)
            return MODBUS_ILLEGAL_DATA_VALUE;
        if (wraps)
            return MODBUS_ILLEGAL_DATA_ADDRESS;
        data = pdu + 6;
    }
    // the dry run: every address must be there and writable; no handler is called
    result = items(entries, count, bits, address, quantity, data, MODBUS_CHECK_WRITE);
    if (result != MODBUS_OK)
        return result;
    result = items(entries, count, bits, address, quantity, data, MODBUS_WRITE);
    if (result != MODBUS_OK)
        return result;
    if (pdu[0] >= 15)
        *length = 5; // function code, address, quantity
    return MODBUS_OK;
}

uint8_t modbusReadBits(const ModbusEntry *entries, uint8_t count, uint8_t *pdu, uint8_t *length)
{
    return request(entries, count, pdu, length, true, false);
}

uint8_t modbusWriteBits(const ModbusEntry *entries, uint8_t count, uint8_t *pdu, uint8_t *length)
{
    return request(entries, count, pdu, length, true, true);
}

uint8_t modbusReadWords(const ModbusEntry *entries, uint8_t count, uint8_t *pdu, uint8_t *length)
{
    return request(entries, count, pdu, length, false, false);
}

uint8_t modbusWriteWords(const ModbusEntry *entries, uint8_t count, uint8_t *pdu, uint8_t *length)
{
    return request(entries, count, pdu, length, false, true);
}

uint8_t modbusRequest(const ModbusMap *map, uint8_t *pdu, uint8_t *length)
{
    uint8_t function = pdu[0];
    const ModbusTable *table = 0;
    bool write = false;
    switch (function)
    {
    case 5:
    case 15:
        write = true;
        // fall through
    case 1:
        table = &map->coils;
        break;
    case 2:
        table = &map->discreteInputs;
        break;
    case 4:
        table = &map->inputRegisters;
        break;
    case 6:
    case 16:
        write = true;
        // fall through
    case 3:
        table = &map->holdingRegisters;
        break;
    }
    uint8_t result = MODBUS_ILLEGAL_FUNCTION;
    if (table)
    {
        ModbusRequestFunction serve = (ModbusRequestFunction)pgm_read_ptr(write ? &table->write : &table->read);
        if (serve)
            result = serve((const ModbusEntry *)pgm_read_ptr(&table->entries), pgm_read_byte(&table->count), pdu, length);
    }
    if (result != MODBUS_OK)
    {
        pdu[0] = function | 0x80;
        pdu[1] = result;
        *length = 2;
    }
    return result;
}
