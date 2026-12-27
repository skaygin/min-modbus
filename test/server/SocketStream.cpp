// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN

// The system headers come first, and on Windows without the parts that define `boolean` and
// `byte` differently from Arduino.h.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET NativeSocket;
typedef int SocketLength;
#define CLOSE_SOCKET closesocket
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int NativeSocket;
typedef socklen_t SocketLength;
#define CLOSE_SOCKET close
#endif

#include "SocketStream.h"

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0 // Linux: no SIGPIPE when the client has gone
#endif

uint16_t SocketStream::listen(uint16_t port)
{
#ifdef _WIN32
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
        return 0;
#endif
    NativeSocket s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if ((long long)s < 0)
        return 0;
    sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);
    SocketLength length = sizeof(address);
    if (bind(s, (sockaddr *)&address, sizeof(address)) != 0 ||
        ::listen(s, 1) != 0 ||
        getsockname(s, (sockaddr *)&address, &length) != 0)
    {
        CLOSE_SOCKET(s);
        return 0;
    }
    listener_ = (long long)s;
    return ntohs(address.sin_port);
}

bool SocketStream::accept()
{
    drop();
    NativeSocket s = ::accept((NativeSocket)listener_, 0, 0);
    if ((long long)s < 0)
        return false;
    int on = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&on, sizeof(on));
    client_ = (long long)s;
    return true;
}

void SocketStream::drop()
{
    if (client_ >= 0)
        CLOSE_SOCKET((NativeSocket)client_);
    client_ = -1;
    inputLength_ = inputNext_ = outputLength_ = 0;
}

// Reads what has arrived into the empty input buffer, waiting at most so long for it.
bool SocketStream::fill(unsigned milliseconds)
{
    if (inputNext_ < inputLength_)
        return true;
    if (client_ < 0)
        return false;
    NativeSocket s = (NativeSocket)client_;
    fd_set readable;
    FD_ZERO(&readable);
    FD_SET(s, &readable);
    timeval timeout;
    timeout.tv_sec = (long)(milliseconds / 1000);
    timeout.tv_usec = (long)(milliseconds % 1000) * 1000;
    if (select((int)s + 1, &readable, 0, 0, &timeout) <= 0)
        return false;
    int count = (int)recv(s, (char *)input_, sizeof(input_), 0);
    if (count <= 0) // closed by the client, or an error
    {
        drop();
        return false;
    }
    inputLength_ = (uint16_t)count;
    inputNext_ = 0;
    return true;
}

void SocketStream::wait(unsigned milliseconds) { fill(milliseconds); }

int SocketStream::available() { return fill(0) ? inputLength_ - inputNext_ : 0; }

int SocketStream::read() { return fill(0) ? input_[inputNext_++] : -1; }

int SocketStream::peek() { return fill(0) ? input_[inputNext_] : -1; }

size_t SocketStream::write(uint8_t value)
{
    if (outputLength_ == sizeof(output_))
        send();
    output_[outputLength_++] = value;
    return 1;
}

void SocketStream::send()
{
    uint16_t sent = 0;
    while (client_ >= 0 && sent < outputLength_)
    {
        int count = (int)::send((NativeSocket)client_, (const char *)output_ + sent, outputLength_ - sent, MSG_NOSIGNAL);
        if (count <= 0)
        {
            drop();
            break;
        }
        sent = (uint16_t)(sent + count);
    }
    outputLength_ = 0;
}
