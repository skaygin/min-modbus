// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
#ifndef MINMODBUS_MODBUS_ASCII_H
#define MINMODBUS_MODBUS_ASCII_H

#include <Arduino.h>
#include "ModbusCommon.h"
#include "ModbusRequest.h"

/**
 * @file ModbusAscii.h
 * @brief A Modbus ASCII server on a Stream.
 */

/**
 * Serves a map to a client that speaks Modbus ASCII on a Stream (a serial port, or anything
 * else that carries characters).
 *
 * @code
 * ModbusAscii modbus(Serial, deviceMap, 1);
 *
 * void setup() { Serial.begin(9600, SERIAL_7E1); }
 * void loop() { modbus.poll(); }
 * @endcode
 *
 * The sketch opens the port; the specification's format for ASCII is 7 data bits with even
 * parity. Several endpoints, each on its own Stream, can serve the same map.
 *
 * A frame is `:`, the bytes as pairs of hex digits (address, function code, data, LRC), CR and
 * LF. Lower-case digits are accepted; the answer has upper-case ones. A frame that is damaged,
 * has a wrong LRC, is for another address or does not fit the buffer is dropped without an
 * answer, as the specification asks. A `:` always starts a new frame.
 *
 * Deviation from the specification: the time between two characters is not measured (the
 * specification calls more than 1 second an error). An unfinished frame is dropped when the
 * next `:` arrives.
 *
 * An endpoint takes MODBUS_FRAME_SIZE + 7 bytes of RAM on AVR (263 by default).
 */
class ModbusAscii
{
public:
    /**
     * @param stream  where the frames come from and the answers go to
     * @param map     the device's tables, in flash
     * @param address the unit address of this device, 1 to 247
     */
    ModbusAscii(Stream &stream, const ModbusMap &map, uint8_t address)
        : stream_(stream), map_(&map), address_(address), state_(0), length_(0), high_(0) {}

    /** The unit address this endpoint answers to. */
    uint8_t address() const { return address_; }
    /** Changes the unit address, 1 to 247: for a device that keeps it in EEPROM. */
    void setAddress(uint8_t address) { address_ = address; }

    /**
     * Call it from loop(). Reads the characters that have arrived and does not wait for more.
     * When they complete a request for this device, the request is carried out and the answer
     * is written to the stream before poll() returns; with a serial port that can take as long
     * as sending the answer does.
     *
     * Address 0 is a broadcast: function codes 05, 06, 15 and 16 are carried out and never
     * answered, any other is dropped.
     *
     * @return true if a request was carried out or answered with an exception; characters
     *         behind it wait for the next call
     */
    bool poll();

private:
    bool process();
    void writeByte(uint8_t value);

    Stream &stream_;
    const ModbusMap *map_;
    uint8_t address_;
    uint8_t state_;
    uint8_t length_; // bytes in buffer_
    uint8_t high_;   // the first digit of a pair
    // the frame in binary: address, PDU, LRC; that is one byte less than an RTU frame
    uint8_t buffer_[MODBUS_FRAME_SIZE - 1];
};

#endif //MINMODBUS_MODBUS_ASCII_H
