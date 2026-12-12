#include "connection.hpp"

bool startListening(int fd, int port) {
    int reuse = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1) {
        std::perror("setsockopt");
        return false;
    }

    auto address = localAddress(port);
    if (bind(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == -1) {
        std::perror("bind");
        return false;
    }
    if (listen(fd, SOMAXCONN) == -1) {
        std::perror("listen");
        return false;
    }
    return true;
}

void handleRequest(int fd) {
    std::string request;
    if (!readLine(fd, request)) {
        return;
    }

    if (request == "ping") {
        std::puts("Received: ping");
        if (sendMessage(fd, "pong\n")) {
            std::puts("Sent: pong");
        }
    } else if (request.compare(0, 4, "say ") == 0 && request.size() > 4) {
        if (sendMessage(fd, "ok\n")) {
            std::puts("say -> message accepted");
        }
    } else {
        std::puts("Unknown command");
        sendMessage(fd, "error: expected ping or say <message>\n");
    }
}

int main(int argc, char *argv[]) {
    if (argc > 2) {
        std::fputs("Usage: server [--port=NUMBER]\n", stderr);
        return 1;
    }
    int port = argc == 1 ? 0 : readPort(argv[1]);
    if (argc == 2 && port == 0) {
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

    sockaddr_in address{};
    socklen_t addressSize = sizeof(address);
    if (getsockname(listener, reinterpret_cast<sockaddr *>(&address), &addressSize) == -1) {
        std::perror("getsockname");
        close(listener);
        return 1;
    }
    port = ntohs(address.sin_port);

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
        std::printf("\nTCP connection accepted on port %d\n", port);
        std::fflush(stdout);
        handleRequest(client);
        if (close(client) == -1) {
            std::perror("close");
        } else {
            std::puts("TCP connection closed");
        }
        std::fflush(stdout);
    }
}
