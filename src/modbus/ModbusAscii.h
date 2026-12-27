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
 * uint8_t frame[MODBUS_FRAME_SIZE];
 * ModbusAscii modbus(Serial, deviceMap, 1, frame);
 *
 * void setup() { Serial.begin(9600, SERIAL_7E1); }
 * void loop() { modbus.poll(); }
 * @endcode
 *
 * The sketch opens the port; the specification's format for ASCII is 7 data bits with even
 * parity. Several endpoints, each on its own Stream, can serve the same map.
 *
 * The frame buffer is an array of MODBUS_FRAME_SIZE bytes that the sketch gives to the
 * endpoint. Endpoints that are polled at the same time need one each. Endpoints of which the
 * sketch polls only one, such as a ModbusAscii and a ModbusRtu on the same port with the mode
 * kept in EEPROM, can be given the same array.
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
 * On an RS-485 line the sketch gives poll() a function that switches the transceiver
 * (ModbusDirection).
 *
 * An endpoint takes 10 bytes of RAM on AVR, and its frame buffer MODBUS_FRAME_SIZE (256 by
 * default).
 */
class ModbusAscii
{
public:
    /**
     * @param stream  where the frames come from and the answers go to
     * @param map     the device's tables, in flash
     * @param address the unit address of this device, 1 to 247
     * @param buffer  the frame buffer: an array of MODBUS_FRAME_SIZE bytes
     */
    ModbusAscii(Stream &stream, const ModbusMap &map, uint8_t address, uint8_t *buffer)
        : stream_(stream), map_(&map), buffer_(buffer), address_(address), state_(0), length_(0), high_(0) {}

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
    bool poll() { return receive(0); }

    /**
     * As poll(), for an RS-485 line: `direction` is called with true before the answer, and
     * with false after flush() of the stream has waited until the last character is sent. It
     * is not called when nothing is answered.
     */
    bool poll(ModbusDirection direction) { return receive(direction); }

private:
    // One body for both: in a sketch that calls only poll() the compiler sees that `direction`
    // is always null and leaves the RS-485 part out (measured on AVR, where builds are
    // optimised as a whole).
    bool receive(ModbusDirection direction);
    bool process(ModbusDirection direction);
    void writeByte(uint8_t value);

    Stream &stream_;
    const ModbusMap *map_;
    // the frame in binary: address, PDU, LRC; that is one byte less than an RTU frame
    uint8_t *buffer_;
    uint8_t address_;
    uint8_t state_;
    uint8_t length_; // bytes in buffer_
    uint8_t high_;   // the first digit of a pair
};

#endif //MINMODBUS_MODBUS_ASCII_H
