#pragma once

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>

inline int readPort(int argc, char *argv[])
{
    if (argc == 1)
    {
        return 5000;
    }
    if (argc == 2)
    {
        char *end;
        long port = std::strtol(argv[1], &end, 10);
        if (port >= 1 && port <= 65535 && *end == '\0')
        {
            return static_cast<int>(port);
        }
    }

    std::fprintf(stderr, "Usage: %s [port from 1 to 65535]\n", argv[0]);
    return 0;
}

inline sockaddr_in localAddress(int port)
{
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return address;
}

inline bool sendMessage(int fd, const char *message)
{
    int sent = 0;
    while (sent < 4)
    {
        auto count = send(fd, message + sent, 4 - sent, MSG_NOSIGNAL);
        if (count == -1 && errno == EINTR)
        {
            continue;
        }
        if (count <= 0)
        {
            std::perror("send");
            return false;
        }
        sent += count;
    }
    return true;
}

inline bool readMessage(int fd, char (&message)[5])
{
    int received = 0;
    while (received < 4)
    {
        auto count = recv(fd, message + received, 4 - received, 0);
        if (count == -1 && errno == EINTR)
        {
            continue;
        }
        if (count == -1)
        {
            std::perror("recv");
            return false;
        }
        if (count == 0)
        {
            std::fputs("Connection closed before a complete message arrived\n", stderr);
            return false;
        }
        received += count;
    }
    message[4] = '\0';
    return true;
}
