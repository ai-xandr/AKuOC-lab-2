#include "connection.hpp"

#include <cstring>

bool exchange(int fd, int port) {
    auto address = localAddress(port);
    if (connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == -1) {
        std::perror("connect");
        return false;
    }

    char reply[5];
    if (!sendMessage(fd, "ping") || !readMessage(fd, reply)) {
        return false;
    }
    if (std::memcmp(reply, "pong", 4) != 0) {
        std::fputs("Expected pong\n", stderr);
        return false;
    }
    std::puts(reply);
    return true;
}

int main(int argc, char* argv[]) {
    int port = readPort(argc, argv);
    if (port == 0) {
        return 1;
    }

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) {
        std::perror("socket");
        return 1;
    }

    bool ok = exchange(fd, port);
    close(fd);
    return ok ? 0 : 1;
}
