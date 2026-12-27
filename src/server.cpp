
#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <vector>
#include <algorithm>
#include <atomic>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "../include/MiniRedis.h"

std::mutex dbMutex;
std::mutex clientsMutex;

std::atomic<bool> running(true);

SOCKET serverSocket = INVALID_SOCKET;
std::vector<SOCKET> activeClients;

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

void requestShutdown() {
    if (!running.exchange(false)) {
        return;
    }

    std::cout << "\nShutting down MiniRedis...\n";

    // Stop accepting new clients.
    if (serverSocket != INVALID_SOCKET) {
        closesocket(serverSocket);
        serverSocket = INVALID_SOCKET;
    }

    // Unblock all active client threads.
    std::lock_guard<std::mutex> lock(clientsMutex);

    for (SOCKET client : activeClients) {
        shutdown(client, SD_BOTH);
    }
}

void handleClient(SOCKET clientSocket, MiniRedis& M) {
    std::cout << "Client connected!\n";

    std::string command;
    char ch;

    while (running) {
        command.clear();
        bool disconnected = false;

        while (true) {
            int bytesReceived = recv(clientSocket, &ch, 1, 0);

            if (bytesReceived <= 0) {
                disconnected = true;
                break;
            }

            if (ch == '\n') {
                break;
            }

            command += ch;
        }

        if (disconnected || !running) {
            break;
        }

        std::cout << "Received: " << command << '\n';

        std::string response;

        if (command == "shutdown") {
            response = "Server shutting down...";
        }
        else {
            std::lock_guard<std::mutex> lock(dbMutex);

            response = M.executeCommand(command);
            M.save();
        }

        if (response.empty() || response.back() != '\n') {
            response += '\n';
        }

        response += '\n';

        if (!sendAll(clientSocket, response)) {
            std::cout << "Send failed\n";
            break;
        }

        if (command == "shutdown") {
            requestShutdown();
            break;
        }
    }

    {
        std::lock_guard<std::mutex> lock(clientsMutex);

        activeClients.erase(
            std::remove(activeClients.begin(), activeClients.end(), clientSocket),
            activeClients.end()
        );
    }

    closesocket(clientSocket);
    std::cout << "Client disconnected.\n";
}

int main() {
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cout << "Winsock initialization failed\n";
        return 1;
    }

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    //

    if (serverSocket == INVALID_SOCKET) {
        std::cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(6379);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cout << "Bind failed: " << WSAGetLastError() << '\n';
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "Server bound to port 6379\n";

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        std::cout << "Listen failed: " << WSAGetLastError() << '\n';
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "MiniRedis server is listening...\n";

    MiniRedis M(3);
    M.load();

    std::vector<std::thread> workers;

    while (running) {
        SOCKET clientSocket = accept(serverSocket, nullptr, nullptr);

        if (clientSocket == INVALID_SOCKET) {
            if (!running) {
                break;
            }

            std::cout << "Accept failed: " << WSAGetLastError() << '\n';
            continue;
        }

        {
            std::lock_guard<std::mutex> lock(clientsMutex);

            if (!running) {
                closesocket(clientSocket);
                break;
            }

            activeClients.push_back(clientSocket);
        }

        workers.emplace_back(handleClient, clientSocket, std::ref(M));
    }

    // Wait for every client thread to finish.
    for (auto& worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    {
        std::lock_guard<std::mutex> lock(dbMutex);
        M.save();
    }

    std::cout << "Database saved. Server stopped.\n";

    WSACleanup();

    return 0;
}
