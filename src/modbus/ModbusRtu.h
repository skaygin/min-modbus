// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
#ifndef MINMODBUS_MODBUS_RTU_H
#define MINMODBUS_MODBUS_RTU_H

#include <Arduino.h>
#include "ModbusCommon.h"
#include "ModbusRequest.h"

/**
 * @file ModbusRtu.h
 * @brief A Modbus RTU server on a Stream.
 */

/**
 * The silence that ends an RTU frame, in microseconds, for a baud rate: 3.5 characters of 11
 * bits, and 1750 above 19200 baud, as the specification says. Worked out by the compiler when
 * the baud rate is a constant.
 */
#define MODBUS_RTU_SILENCE(baud) ((baud) > 19200UL ? 1750UL : (38500000UL + (baud) - 1) / (baud))

/**
 * Serves a map to a client that speaks Modbus RTU on a Stream.
 *
 * @code
 * uint8_t frame[MODBUS_FRAME_SIZE];
 * ModbusRtu modbus(Serial, deviceMap, 1, frame, MODBUS_RTU_SILENCE(9600));
 *
 * void setup() { Serial.begin(9600, SERIAL_8E1); }
 * void loop() { modbus.poll(); }
 * @endcode
 *
 * The sketch opens the port; the specification's format for RTU is 8 data bits with even
 * parity, or 8 data bits and two stop bits without parity. The frame buffer is as for
 * ModbusAscii, and an endpoint of each kind can share one when the sketch polls only one of
 * them.
 *
 * A frame is the bytes as they are (address, function code, data, CRC low, CRC high) and ends
 * when the line has been silent for the time given to the constructor. The endpoint sees the
 * line only when poll() is called, so loop() has to call it more often than once in that time
 * while a frame arrives: a frame is taken as complete at the first call that finds nothing new
 * and the silence over. A frame with a wrong CRC, for another address, shorter than four bytes
 * or longer than the buffer is dropped without an answer, as the specification asks.
 *
 * Deviation from the specification: a gap of more than 1.5 characters inside a frame is not
 * noticed (the specification has such a frame dropped). A polled Stream does not show when a
 * byte arrived. What such a gap damages is caught by the CRC.
 *
 * On an RS-485 line the sketch gives poll() a function that switches the transceiver
 * (ModbusDirection).
 *
 * An endpoint takes 17 bytes of RAM on AVR, and its frame buffer MODBUS_FRAME_SIZE (256 by
 * default).
 */
class ModbusRtu
{
public:
    /**
     * @param stream  where the frames come from and the answers go to
     * @param map     the device's tables, in flash
     * @param address the unit address of this device, 1 to 247
     * @param buffer  the frame buffer: an array of MODBUS_FRAME_SIZE bytes
     * @param silence the silence that ends a frame, in microseconds: MODBUS_RTU_SILENCE(baud).
     *                A longer time is allowed and helps when bytes arrive in bursts, as they
     *                do through some USB adapters; the answer then starts that much later
     */
    ModbusRtu(Stream &stream, const ModbusMap &map, uint8_t address, uint8_t *buffer, uint32_t silence)
        : stream_(stream), map_(&map), buffer_(buffer), silence_(silence), last_(0), length_(0), address_(address) {}

    /** The unit address this endpoint answers to. */
    uint8_t address() const { return address_; }
    /** Changes the unit address, 1 to 247: for a device that keeps it in EEPROM. */
    void setAddress(uint8_t address) { address_ = address; }
    /** Changes the silence that ends a frame: for a device that keeps its baud rate in EEPROM. */
    void setSilence(uint32_t silence) { silence_ = silence; }

    /**
     * Call it from loop(). Reads the bytes that have arrived and does not wait for more. When
     * the line has been silent long enough after a request for this device, the request is
     * carried out and the answer is written to the stream before poll() returns; with a serial
     * port that can take as long as sending the answer does.
     *
     * Address 0 is a broadcast: function codes 05, 06, 15 and 16 are carried out and never
     * answered, any other is dropped.
     *
     * @return true if a request was carried out or answered with an exception
     */
    bool poll()
    {
        uint16_t length = receive();
        if (length > 1)
            stream_.write(buffer_, length);
        return length != 0;
    }

    /**
     * As poll(), for an RS-485 line: `direction` is called with true before the answer, and
     * with false after flush() of the stream has waited until the last byte is sent. It is not
     * called when nothing is answered.
     */
    bool poll(ModbusDirection direction)
    {
        uint16_t length = receive();
        if (length > 1)
        {
            direction(true);
            stream_.write(buffer_, length);
            stream_.flush();
            direction(false);
        }
        return length != 0;
    }

private:
    // 0: no request; 1: carried out, nothing to send; else the length of the answer in the buffer
    uint16_t receive();
    uint16_t process(uint16_t length);

    Stream &stream_;
    const ModbusMap *map_;
    uint8_t *buffer_;  // the frame: address, PDU, CRC
    uint32_t silence_; // microseconds
    uint32_t last_;    // micros() when a byte was last read
    uint16_t length_;  // bytes in the buffer; MODBUS_FRAME_SIZE + 1: the frame is too long
    uint8_t address_;
};

#endif //MINMODBUS_MODBUS_RTU_H
