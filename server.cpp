#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <ctime>
#include <cstdlib>

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(12345);

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    std::cout << "UDP Server started on port 12345" << std::endl;

    char buffer[1024];
    sockaddr_in clientAddr{};
    int clientAddrLen = sizeof(clientAddr);

    while (true) {
        int bytesReceived = recvfrom(serverSocket, buffer, sizeof(buffer) - 1, 0, (sockaddr*)&clientAddr, &clientAddrLen);

        if (bytesReceived > 0) {
            buffer[bytesReceived] = '\0';

            int randomVal = std::rand() % 10;
            if (randomVal < 3) {
                std::cout << "Packet dropped intentionally." << std::endl;
                continue;
            }

            sendto(serverSocket, buffer, bytesReceived, 0, (sockaddr*)&clientAddr, clientAddrLen);
            std::cout << "Packet echoed: " << buffer << std::endl;
        }
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}