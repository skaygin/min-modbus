// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
#ifndef MINMODBUS_TESTER_STREAM_H
#define MINMODBUS_TESTER_STREAM_H
#include <Arduino.h>

// A Stream for tests: what a test puts in is read by the code under test, and what that code
// writes is kept for the test to compare. Taken from MinShell; it carries text. Frames with
// binary content, and a longer input, come with the first endpoint.

#define INBUFSIZE 90
#ifndef RESPONSEBUFSIZE
#define RESPONSEBUFSIZE 512 // longer than the longest answer
#endif

class TesterStream : public Stream
{
private:
    uint8_t responsebuf[RESPONSEBUFSIZE + 1];
    uint8_t *responseptr;
    int responselen;
    uint8_t inbuf[INBUFSIZE]; // circular
    uint8_t *inhead;
    uint8_t *intail;

public:
    TesterStream()
    {
        inhead = &inbuf[0];
        intail = &inbuf[0];
        reset_response();
    }

    void reset_response()
    {
        responselen = 0;
        responseptr = &responsebuf[0];
    }

    void input(const __FlashStringHelper *txt)
    {
        PGM_P p = reinterpret_cast<PGM_P>(txt);
        int n = 0;
        while (n <= 255)
        {
            unsigned char c = pgm_read_byte_near(p++);
            if (c == 0)
                break;
            *(inhead++) = c;
            if ((int)(inhead - &inbuf[0]) >= INBUFSIZE)
                inhead = &inbuf[0];
            n++;
        }
    }

    // one character, also NUL, which input() cannot carry
    void inputChar(char c)
    {
        *(inhead++) = c;
        if ((int)(inhead - &inbuf[0]) >= INBUFSIZE)
            inhead = &inbuf[0];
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
        int c = *(intail++);
        if ((int)(intail - &inbuf[0]) >= INBUFSIZE)
            intail = &inbuf[0];
        return c;
    }
    virtual int peek()
    {
        return available() ? *intail : -1;
    }

    virtual size_t write(uint8_t c)
    {
        // Serial.write(c);
        if (responselen >= RESPONSEBUFSIZE)
        {
            responsebuf[RESPONSEBUFSIZE] = '!';
            return 0;
        }
        *(responseptr++) = c;
        responselen++;
        return 1;
    }

    char *response()
    {
        responsebuf[responselen] = 0;
        reset_response();
        // Serial.println((char *)responseptr);
        return (char *)responseptr;
    }
};

#endif //MINMODBUS_TESTER_STREAM_H