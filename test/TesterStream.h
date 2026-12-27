// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
#ifndef MINMODBUS_TESTER_STREAM_H
#define MINMODBUS_TESTER_STREAM_H
#include <Arduino.h>

// A Stream for tests: what a test puts in is read by the code under test, and what that code
// writes is kept for the test to compare. After MinShell's, with room for a whole Modbus ASCII
// frame (513 characters) in each direction. A board with little RAM sets the two sizes lower
// before including this file.
#ifndef TESTER_INPUT_SIZE
#define TESTER_INPUT_SIZE 600
#endif
#ifndef TESTER_OUTPUT_SIZE
#define TESTER_OUTPUT_SIZE 600
#endif

class TesterStream : public Stream
{
private:
    uint8_t outbuf[TESTER_OUTPUT_SIZE + 1];
    uint16_t outlen;
    uint8_t inbuf[TESTER_INPUT_SIZE]; // circular
    uint16_t inhead;
    uint16_t intail;

public:
    TesterStream() : outlen(0), inhead(0), intail(0) {}

    // one character for the code under test to read; also NUL
    void inputChar(char c)
    {
        inbuf[inhead++] = (uint8_t)c;
        if (inhead >= TESTER_INPUT_SIZE)
            inhead = 0;
    }

    // a text for the code under test to read
    void input(const char *txt)
    {
        while (*txt)
            inputChar(*txt++);
    }

    // the same for a text in flash: input(F("..."))
    void input(const __FlashStringHelper *txt)
    {
        PGM_P p = reinterpret_cast<PGM_P>(txt);
        char c;
        while ((c = (char)pgm_read_byte_near(p++)) != 0)
            inputChar(c);
    }

    uint8_t flushcount = 0; // number of flush() calls
    virtual void flush() { flushcount++; }

    virtual int available()
    {
        return inhead != intail;
    }

    virtual int read()
    {
        if (!available())
            return -1;
        int c = inbuf[intail++];
        if (intail >= TESTER_INPUT_SIZE)
            intail = 0;
        return c;
    }

    virtual int peek()
    {
        return available() ? inbuf[intail] : -1;
    }

    // What is written beyond the size is lost, and the last character kept becomes '!'.
    virtual size_t write(uint8_t c)
    {
        if (outlen >= TESTER_OUTPUT_SIZE)
        {
            outbuf[TESTER_OUTPUT_SIZE - 1] = '!';
            return 0;
        }
        outbuf[outlen++] = c;
        return 1;
    }
    using Print::write;

    // number of characters written since the last response()
    uint16_t responseLength() const { return outlen; }

    // what was written since the last call, as a text; the next call starts empty
    char *response()
    {
        outbuf[outlen] = 0;
        outlen = 0;
        return (char *)outbuf;
    }
};

#endif //MINMODBUS_TESTER_STREAM_H
