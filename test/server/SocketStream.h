// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// A Stream on a TCP connection, for the desktop server of the pymodbus tests (main.cpp).
// Winsock on Windows, POSIX sockets elsewhere. Desktop only; not part of the library.
#ifndef MINMODBUS_SOCKET_STREAM_H
#define MINMODBUS_SOCKET_STREAM_H

#include <Arduino.h>

class SocketStream : public Stream
{
public:
    SocketStream() : listener_(-1), client_(-1), inputLength_(0), inputNext_(0), outputLength_(0) {}

    /**
     * Listens on 127.0.0.1.
     * @param port the port, or 0 for one that is free
     * @return the port, or 0 if that failed
     */
    uint16_t listen(uint16_t port);
    /** Waits for a client and takes it; an earlier client is closed. False on an error. */
    bool accept();
    /** False once the client has closed the connection. */
    bool connected() const { return client_ >= 0; }
    /** Waits until a character has arrived or the client has gone, at most `milliseconds`. */
    void wait(unsigned milliseconds);
    /** Sends what was written. Writes are collected, so that an answer goes out as one piece. */
    void send();

    int available() override;
    int read() override;
    int peek() override;
    size_t write(uint8_t value) override;
    using Print::write;

private:
    bool fill(unsigned milliseconds);
    void drop();

    long long listener_; // wide enough for a Winsock SOCKET
    long long client_;
    uint16_t inputLength_;
    uint16_t inputNext_;
    uint16_t outputLength_;
    uint8_t input_[1024];
    uint8_t output_[1024];
};

#endif // MINMODBUS_SOCKET_STREAM_H
