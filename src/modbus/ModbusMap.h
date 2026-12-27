// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
#ifndef MINMODBUS_MODBUS_MAP_H
#define MINMODBUS_MODBUS_MAP_H

#include <Arduino.h>
#include "ModbusCommon.h"

/**
 * @file ModbusMap.h
 * @brief The register map: table entries, the handlers behind them and the lookup of one item.
 *
 * A Modbus table (coils, discrete inputs, input registers or holding registers) is described by
 * an array of entries in flash. Each entry maps a block of addresses to a handler, the function
 * that reads or writes one item of the block:
 *
 * @code
 * uint16_t settings[8];
 * uint32_t counter;
 * const uint16_t identity[] PROGMEM = {0x1234, 0x0100};
 *
 * const ModbusEntry holdingRegisters[] PROGMEM = {
 *     MODBUS_RAM_WORDS(0x0000, settings, 8),
 *     MODBUS_READONLY(MODBUS_RAM_WORDS_SWAPPED(0x0100, &counter, 2)),
 *     MODBUS_ROM_WORDS(0x0200, identity, 2),
 * };
 * @endcode
 *
 * The entries need no order and may leave gaps. Blocks should not overlap: the first entry
 * that holds an address serves it. The map itself takes no RAM, and a handler that no entry
 * names is not linked.
 */

/**
 * Reads or writes one item of an entry.
 *
 * @param argument the argument of the entry: for the library's handlers where the data is
 * @param index    the item inside the entry, 0 for its first address
 * @param value    write: the value to store; read: where to put the value. A bit is 0 or 1
 * @param write    true for a write
 * @return MODBUS_OK or an exception code
 */
typedef uint8_t (*ModbusHandler)(const void *argument, uint8_t index, uint16_t *value, bool write);

/** Entry flag: the block cannot be written. A write request that touches it is refused whole. */
const uint8_t MODBUS_ENTRY_READONLY = 0x01;

/** The argument of an entry: a pointer, or a number such as an EEPROM address. */
union ModbusArgument
{
    const void *pointer;
    uintptr_t number;
    constexpr ModbusArgument(const void *p) : pointer(p) {}
    constexpr ModbusArgument(uintptr_t n) : number(n) {}
};

/**
 * One block of a table: 8 bytes of flash on AVR. Written with the MODBUS_... macros below.
 */
struct ModbusEntry
{
    uint16_t start;         /**< address of the first item */
    uint8_t count;          /**< number of items, 1 to 255; a longer block takes two entries */
    uint8_t flags;          /**< MODBUS_ENTRY_READONLY or 0 */
    ModbusHandler handler;  /**< reads and writes one item */
    ModbusArgument argument; /**< passed to the handler */

    constexpr ModbusEntry(uint16_t s, uint8_t c, uint8_t f, ModbusHandler h, const void *a)
        : start(s), count(c), flags(f), handler(h), argument(a) {}
    constexpr ModbusEntry(uint16_t s, uint8_t c, uint8_t f, ModbusHandler h, uintptr_t a)
        : start(s), count(c), flags(f), handler(h), argument(a) {}
    /** A copy of an entry with further flags. */
    constexpr ModbusEntry(const ModbusEntry &e, uint8_t f)
        : start(e.start), count(e.count), flags(e.flags | f), handler(e.handler), argument(e.argument) {}
};

// ---- the library's handlers ----------------------------------------------------------------
// A sketch does not call them; it names them through the macros below.

/** 16-bit constants in flash (an array with PROGMEM). Refuses a write. */
uint8_t modbusRomWords(const void *argument, uint8_t index, uint16_t *value, bool write);
/** 16-bit variables in RAM. */
uint8_t modbusRamWords(const void *argument, uint8_t index, uint16_t *value, bool write);
/** 16-bit variables in RAM, each pair in swapped order: a 32-bit variable, high word first on AVR and ESP32. */
uint8_t modbusRamWordsSwapped(const void *argument, uint8_t index, uint16_t *value, bool write);
/** 8-bit variables in RAM, one for each register. A value above 255 is refused with exception 03. */
uint8_t modbusRamBytes(const void *argument, uint8_t index, uint16_t *value, bool write);
/** Bits packed in bytes in RAM, eight for each byte, the lowest bit first. */
uint8_t modbusRamBits(const void *argument, uint8_t index, uint16_t *value, bool write);

// EEPROM entries, on AVR and on ESP32.
//
// On ESP32 the EEPROM is a copy in RAM of a block in flash, and the sketch owns both ends of
// it: EEPROM.begin(size) in setup(), without which every item reads 0 and a write is lost, and
// EEPROM.commit() after a request, without which a write is lost at the next reset:
//
//     if (modbus.poll())
//         EEPROM.commit();
//
// commit() writes the block only if a byte has changed. The library never calls it, so the
// client has its answer before the flash is written and does not learn of a commit that fails.
#if defined(__AVR__) || defined(MINMODBUS_NATIVE) || defined(ARDUINO_ARCH_ESP32)
/** 16-bit values in EEPROM, low byte first. A write changes only the bytes that differ. */
uint8_t modbusEepromWords(const void *argument, uint8_t index, uint16_t *value, bool write);
/** Bytes in EEPROM, one for each register. A value above 255 is refused with exception 03; a byte is written only if it differs. */
uint8_t modbusEepromBytes(const void *argument, uint8_t index, uint16_t *value, bool write);
#endif

// ---- entries -------------------------------------------------------------------------------

/** Any entry: for a handler of the sketch that takes an argument (a pointer). */
#define MODBUS_ENTRY(start, count, flags, handler, argument) \
    ModbusEntry((start), (count), (flags), (handler), static_cast<const void *>(argument))

/** `count` 16-bit constants from the PROGMEM array `array`. Read-only. */
#define MODBUS_ROM_WORDS(start, array, count) \
    ModbusEntry((start), (count), MODBUS_ENTRY_READONLY, modbusRomWords, static_cast<const void *>(array))
/** `count` registers from the uint16_t array (or the address of a variable) `array`. */
#define MODBUS_RAM_WORDS(start, array, count) \
    ModbusEntry((start), (count), 0, modbusRamWords, static_cast<const void *>(array))
/**
 * As MODBUS_RAM_WORDS, with the two words of each pair exchanged. For 32-bit variables and
 * floats that the client expects high word first: `MODBUS_RAM_WORDS_SWAPPED(a, &counter, 2)`.
 * `count` is even. The client can still write one half alone.
 */
#define MODBUS_RAM_WORDS_SWAPPED(start, array, count) \
    ModbusEntry((start), (count), 0, modbusRamWordsSwapped, static_cast<const void *>(array))
/**
 * `count` registers, each one byte of the uint8_t array `array`. A value above 255 is refused
 * with exception 03 while writing, as a function entry refuses: the items of the request
 * before it are written by then.
 */
#define MODBUS_RAM_BYTES(start, array, count) \
    ModbusEntry((start), (count), 0, modbusRamBytes, static_cast<const void *>(array))
/** `count` bits from the uint8_t array `array`, eight in a byte. For coils and discrete inputs. */
#define MODBUS_RAM_BITS(start, array, count) \
    ModbusEntry((start), (count), 0, modbusRamBits, static_cast<const void *>(array))
/** `count` registers of two EEPROM bytes each, from EEPROM address `offset`. On ESP32 the sketch commits, see above. */
#define MODBUS_EEPROM_WORDS(start, offset, count) \
    ModbusEntry((start), (count), 0, modbusEepromWords, static_cast<uintptr_t>(offset))
/** `count` registers of one EEPROM byte each, from EEPROM address `offset`. Values as for MODBUS_RAM_BYTES. */
#define MODBUS_EEPROM_BYTES(start, offset, count) \
    ModbusEntry((start), (count), 0, modbusEepromBytes, static_cast<uintptr_t>(offset))
/**
 * `count` items served by `function`, a ModbusHandler written in the sketch. Its `argument` is
 * null. It is not called when a write request is checked, so it can refuse a value only while
 * writing; the items of the request before it are written by then.
 */
#define MODBUS_FUNCTION(start, function, count) \
    ModbusEntry((start), (count), 0, (function), static_cast<uintptr_t>(0))
/** Makes an entry read-only: `MODBUS_READONLY(MODBUS_RAM_WORDS(0x10, status, 4))`. */
#define MODBUS_READONLY(entry) ModbusEntry((entry), MODBUS_ENTRY_READONLY)

// ---- lookup --------------------------------------------------------------------------------

/** What modbusItem() does with the item. */
enum ModbusOperation : uint8_t
{
    MODBUS_CHECK_WRITE, /**< only whether the address exists and can be written; no handler is called */
    MODBUS_READ,
    MODBUS_WRITE
};

/**
 * Finds the entry that holds one address and reads, writes or checks that item.
 * Used by the request code; a sketch does not need it.
 *
 * @param entries   the table, in flash
 * @param count     number of entries
 * @param address   the address of the item
 * @param value     as for ModbusHandler; not used by MODBUS_CHECK_WRITE
 * @param operation what to do
 * @return MODBUS_OK; MODBUS_ILLEGAL_DATA_ADDRESS if no entry holds the address, or for
 *         MODBUS_CHECK_WRITE if the entry is read-only; else what the handler returns
 */
uint8_t modbusItem(const ModbusEntry *entries, uint8_t count, uint16_t address, uint16_t *value, ModbusOperation operation);

#endif //MINMODBUS_MODBUS_MAP_H
