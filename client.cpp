#include "connection.hpp"

#include <iostream>
#include <vector>

bool readReply(int fd, std::string_view request) {
    std::string reply;
    if (!readLine(fd, reply)) {
        std::cerr << "Incomplete server response\n";
        return false;
    }

    if (request == "ping" && reply == "pong") {
        std::cout << "Received: pong\n";
        return true;
    }
    if (request != "ping" && reply == "ok") {
        std::cout << "ok\n";
        return true;
    }
    std::cerr << "Unexpected server response\n";
    return false;
}

bool validRequest(std::string_view request) {
    if (request != "ping" &&
        (request.compare(0, 4, "say ") != 0 || request.size() == 4)) {
        std::cerr << "Commands: ping, say <message>, history, exit\n";
        return false;
    }
    if (request.size() > maxRequestSize || request.find_first_of("\r\n") != std::string::npos) {
        std::cerr << "Message must fit on one line (up to 1020 bytes)\n";
        return false;
    }

    return true;
}

int connectToServer(int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) {
        std::perror("socket");
        return -1;
    }

    auto address = localAddress(port);
    if (connect(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == -1) {
        std::perror("connect");
        close(fd);
        return -1;
    }

    return fd;
}

bool exchange(int port, const std::string &request, std::vector<std::string> &history) {
    if (request == "history") {
        for (const auto &message : history) {
            std::cout << message << '\n';
        }
        return true;
    }
    if (!validRequest(request)) {
        return false;
    }
    int fd = connectToServer(port);
    if (fd == -1) {
        return false;
    }

    bool ok = sendMessage(fd, request + '\n') && readReply(fd, request);
    close(fd);
    if (ok && request.compare(0, 4, "say ") == 0) {
        history.push_back(request.substr(4));
    }
    return ok;
}

int main(int argc, char *argv[]) {
    int port = readPort(argv[1]);
    if (port == 0) {
        return 1;
    }

    std::vector<std::string> history;
    if (argc == 3 || (argc == 4 && std::string_view(argv[2]) == "say")) {
        std::string request = argc == 3 ? argv[2] : std::string("say ") + argv[3];
        return exchange(port, request, history) ? 0 : 1;
    }
    if (argc > 2) {
        std::cerr << "Usage: client --port=NUMBER [ping | history | say \"message\"]\n";
        return 1;
    }

    std::cout << "Commands: ping, say <message>, history, exit\n";
    std::string request;
    while (std::cout << "> " && std::getline(std::cin, request)) {
        if (request == "exit") {
            break;
        }
        if (!request.empty()) {
            exchange(port, request, history);
        }
    }
}
