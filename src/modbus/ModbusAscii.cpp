// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
#include "ModbusAscii.h"

// Framing after "MODBUS over Serial Line" V1.02, section 2.5.2
// (docs/reference/20-serial-line.md, section 4).

enum
{
    ASCII_IDLE,      // waiting for ':'
    ASCII_HIGH,      // waiting for the first digit of a pair, or CR
    ASCII_LOW,       // waiting for the second digit
    ASCII_LINE_FEED, // CR came, waiting for LF
};

// 0 to 15, or 0xFF if the character is not a hex digit
static uint8_t hexValue(uint8_t c)
{
    if (c >= '0' && c <= '9')
        return (uint8_t)(c - '0');
    c |= 0x20; // lower case
    if (c >= 'a' && c <= 'f')
        return (uint8_t)(c - 'a' + 10);
    return 0xFF;
}

bool ModbusAscii::receive(ModbusDirection direction)
{
    int c;
    while ((c = stream_.read()) >= 0)
    {
        if (c == ':')
        {
            // always a new frame, whatever was being received
            state_ = ASCII_HIGH;
            length_ = 0;
            continue;
        }
        uint8_t state = state_;
        state_ = ASCII_IDLE; // unless the character is the one expected
        if (state == ASCII_IDLE)
            continue;
        if (state == ASCII_LINE_FEED)
        {
            if (c == '\n' && process(direction))
                return true;
            continue;
        }
        if (c == '\r')
        {
            if (state == ASCII_HIGH)
                state_ = ASCII_LINE_FEED;
            continue;
        }
        uint8_t digit = hexValue((uint8_t)c);
        if (digit > 15)
            continue;
        if (state == ASCII_HIGH)
        {
            high_ = digit;
            state_ = ASCII_LOW;
        }
        else if (length_ < MODBUS_FRAME_SIZE - 1) // a frame that is too long is dropped
        {
            buffer_[length_++] = (uint8_t)((high_ << 4) | digit);
            state_ = ASCII_HIGH;
        }
    }
    return false;
}

// A whole frame is in the buffer. True if it was a request for this device.
bool ModbusAscii::process(ModbusDirection direction)
{
    uint8_t length = length_;
    if (length < 3) // address, function code, LRC
        return false;
    // the LRC makes the sum of all bytes 0
    uint8_t sum = 0;
    for (uint8_t i = 0; i < length; i++)
        sum = (uint8_t)(sum + buffer_[i]);
    if (sum != 0)
        return false;
    uint8_t address = buffer_[0];
    if (address == 0)
    {
        uint8_t function = buffer_[1];
        if (function != 5 && function != 6 && function != 15 && function != 16)
            return false;
    }
    else if (address != address_)
        return false;

    length = (uint8_t)(length - 2); // the PDU
    modbusRequest(map_, buffer_ + 1, &length);
    if (address == 0)
        return true; // a broadcast is never answered

    if (direction)
        direction(true);
    stream_.write(':');
    sum = 0;
    for (uint8_t i = 0; i <= length; i++) // the address and the PDU
    {
        sum = (uint8_t)(sum + buffer_[i]);
        writeByte(buffer_[i]);
    }
    writeByte((uint8_t)(0 - sum));
    stream_.write('\r');
    stream_.write('\n');
    if (direction)
    {
        stream_.flush(); // until the last character has left the port
        direction(false);
    }
    return true;
}

void ModbusAscii::writeByte(uint8_t value)
{
    static const char digits[] PROGMEM = "0123456789ABCDEF";
    stream_.write(pgm_read_byte(digits + (value >> 4)));
    stream_.write(pgm_read_byte(digits + (value & 15)));
}
