#pragma once

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <string>

inline constexpr std::size_t maxRequestSize = 1024;

inline int readPort(const char *argument) {
    const std::string prefix = "--port=";
    const std::string flag = argument == nullptr ? "" : argument;
    if (flag.compare(0, prefix.size(), prefix) != 0) {
        std::fputs("Specify --port=NUMBER (1 to 65535)\n", stderr);
        return 0;
    }
    const std::string value = flag.substr(prefix.size());
    char *end;
    long port = std::strtol(value.c_str(), &end, 10);
    if (value.find_first_not_of("0123456789") != std::string::npos ||
        port < 1 || port > 65535 || *end != '\0') {
        std::fputs("Invalid port. Use a number from 1 to 65535\n", stderr);
        return 0;
    }
    return static_cast<int>(port);
}

inline sockaddr_in localAddress(int port) {
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return address;
}

inline bool sendMessage(int fd, const std::string &message) {
    std::size_t sent = 0;
    while (sent < message.size()) {
        auto count = send(fd, message.data() + sent, message.size() - sent, MSG_NOSIGNAL);
        if (count == -1 && errno == EINTR) {
            continue;
        }
        if (count == -1) {
            std::perror("send");
            return false;
        }
        if (count == 0) {
            std::fputs("Incomplete send\n", stderr);
            return false;
        }
        sent += count;
    }
    return true;
}

inline bool readLine(int fd, std::string &line) {
    while (true) {
        char byte;
        auto count = recv(fd, &byte, 1, 0);
        if (count == -1 && errno == EINTR) {
            continue;
        }
        if (count == -1) {
            std::perror("recv");
            return false;
        }
        if (count == 0) {
            if (!line.empty()) {
                std::fputs("Connection closed before the end of the line\n", stderr);
            }
            return false;
        }
        if (byte == '\n') {
            return true;
        }
        if (line.size() == maxRequestSize) {
            std::fputs("Received line too long\n", stderr);
            return false;
        }
        line += byte;
    }
}
