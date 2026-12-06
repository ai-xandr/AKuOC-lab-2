#include "connection.hpp"

#include <cstring>

bool startListening(int fd, int port) {
    int reuse = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1) {
        std::perror("setsockopt");
        return false;
    }

    auto address = localAddress(port);
    if (bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == -1) {
        std::perror("bind");
        return false;
    }
    if (listen(fd, SOMAXCONN) == -1) {
        std::perror("listen");
        return false;
    }
    return true;
}

void replyToPing(int fd) {
    char message[5];
    if (!readMessage(fd, message)) {
        return;
    }
    if (std::memcmp(message, "ping", 4) != 0) {
        std::fputs("Expected ping\n", stderr);
        return;
    }
    sendMessage(fd, "pong");
}

int main(int argc, char* argv[]) {
    int port = readPort(argc, argv);
    if (port == 0) {
        return 1;
    }

    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener == -1) {
        std::perror("socket");
        return 1;
    }
    if (!startListening(listener, port)) {
        close(listener);
        return 1;
    }

    std::printf("Listening on 127.0.0.1:%d\n", port);
    std::fflush(stdout);
    while (true) {
        int client = accept(listener, nullptr, nullptr);
        if (client == -1 && errno == EINTR) {
            continue;
        }
        if (client == -1) {
            std::perror("accept");
            close(listener);
            return 1;
        }
        replyToPing(client);
        close(client);
    }
}
