// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
#include "ModbusRtu.h"

// Framing after "MODBUS over Serial Line" V1.02, section 2.5.1
// (docs/reference/20-serial-line.md, section 3).

// The CRC of section 6.2.2, bit by bit: no table, 8 shifts for each byte. The value has the
// byte that is sent first in its low half. The CRC of a frame with its own CRC is 0.
static uint16_t crc16(const uint8_t *data, uint16_t length)
{
    uint16_t crc = 0xFFFF;
    while (length--)
    {
        crc ^= *data++;
        for (uint8_t i = 8; i; i--)
            crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0xA001) : (uint16_t)(crc >> 1);
    }
    return crc;
}

bool ModbusRtu::poll()
{
    int c = stream_.read();
    uint32_t now = (uint32_t)micros();
    if (c >= 0)
    {
        do
        {
            if (length_ < MODBUS_FRAME_SIZE)
                buffer_[length_] = (uint8_t)c;
            if (length_ <= MODBUS_FRAME_SIZE) // one past the size marks a frame that is too long
                length_++;
        } while ((c = stream_.read()) >= 0);
        last_ = now;
        return false;
    }
    uint16_t length = length_;
    if (length == 0 || (uint32_t)(now - last_) < silence_)
        return false;
    length_ = 0;
    return process(length);
}

// The line is silent after `length` bytes. True if they were a request for this device.
bool ModbusRtu::process(uint16_t length)
{
    // address, function code and CRC at least; and not more than the buffer holds
    if (length < 4 || length > MODBUS_FRAME_SIZE || crc16(buffer_, length) != 0)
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

    uint8_t pduLength = (uint8_t)(length - 3);
    modbusRequest(map_, buffer_ + 1, &pduLength);
    if (address == 0)
        return true; // a broadcast is never answered

    length = (uint16_t)(pduLength + 1); // the address and the PDU
    uint16_t crc = crc16(buffer_, length);
    buffer_[length++] = (uint8_t)crc;
    buffer_[length++] = (uint8_t)(crc >> 8);
    stream_.write(buffer_, length);
    return true;
}
