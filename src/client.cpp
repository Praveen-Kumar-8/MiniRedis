
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

bool sendAll(SOCKET socket, const std::string& message) {
    int totalSent = 0;
    int length = static_cast<int>(message.size());

    while (totalSent < length) {
        int bytesSent = send(
            socket,
            message.c_str() + totalSent,
            length - totalSent,
            0
        );

        if (bytesSent <= 0) {
            return false;
        }

        totalSent += bytesSent;
    }

    return true;
}

bool recvResponse(SOCKET socket, std::string& response) {
    response.clear();
    char ch;
    int newlineCount = 0;

    while (true) {
        int bytesReceived = recv(socket, &ch, 1, 0);

        if (bytesReceived <= 0) {
            return false;
        }

        response += ch;

        if (ch == '\n') {
            newlineCount++;
        }
        else {
            newlineCount = 0;
        }

        if (newlineCount == 2) {
            response.pop_back();
            response.pop_back();
            return true;
        }
    }
}

int main() {
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cout << "Winsock initialization failed\n";
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        std::cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(6379);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cout << "Connection failed: " << WSAGetLastError() << '\n';
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "================================\n";
    std::cout << "       MiniRedis v1.0\n";
    std::cout << "================================\n";
    std::cout << "Connected to localhost:6379\n";
    std::cout << "Type 'help' for available commands.\n\n";

    std::string message;

    while (true) {
        std::cout << "MiniRedis> ";

        if (!std::getline(std::cin, message)) {
            break;
        }

        if (message == "exit") {
            break;
        }

        message += '\n';

        if (!sendAll(clientSocket, message)) {
            std::cout << "Send failed\n";
            break;
        }

        std::string response;

        if (!recvResponse(clientSocket, response)) {
            std::cout << "Server disconnected or receive failed\n";
            break;
        }

        std::cout << response << '\n';

        if (message == "shutdown") {
            break;
        }
    }

    std::cout << "Disconnected.\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
