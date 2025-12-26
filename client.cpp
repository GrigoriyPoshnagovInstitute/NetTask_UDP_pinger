#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <vector>
#include <chrono>
#include <algorithm>
#include <numeric>

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    DWORD timeout = 1000;
    if (setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout)) < 0) {
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(12345);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    std::cout << "Pinging 127.0.0.1 with UDP data:" << std::endl;

    std::vector<double> rttList;
    int receivedCount = 0;
    int totalPackets = 10;

    for (int i = 1; i <= totalPackets; ++i) {
        auto now = std::chrono::system_clock::now();
        auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();

        std::string message = "Ping " + std::to_string(i) + " " + std::to_string(timestamp);

        auto start = std::chrono::high_resolution_clock::now();

        int sendResult = sendto(clientSocket, message.c_str(), message.length(), 0, (sockaddr*)&serverAddr, sizeof(serverAddr));

        if (sendResult == SOCKET_ERROR) {
            std::cout << "Send failed." << std::endl;
            continue;
        }

        char buffer[1024];
        sockaddr_in fromAddr{};
        int fromLen = sizeof(fromAddr);

        int bytesReceived = recvfrom(clientSocket, buffer, sizeof(buffer), 0, (sockaddr*)&fromAddr, &fromLen);

        auto end = std::chrono::high_resolution_clock::now();

        if (bytesReceived > 0) {
            std::chrono::duration<double, std::milli> rtt = end - start;
            double rttMs = rtt.count();
            rttList.push_back(rttMs);
            receivedCount++;
            buffer[bytesReceived] = '\0';
            std::cout << "Reply from 127.0.0.1: bytes=" << bytesReceived << " time=" << rttMs << "ms" << std::endl;
        } else {
            std::cout << "Request timed out." << std::endl;
        }
    }

    std::cout << "\nPing statistics for 127.0.0.1:" << std::endl;
    std::cout << "    Packets: Sent = " << totalPackets << ", Received = " << receivedCount
              << ", Lost = " << (totalPackets - receivedCount)
              << " (" << (100.0 * (totalPackets - receivedCount) / totalPackets) << "% loss)" << std::endl;

    if (!rttList.empty()) {
        double minRtt = *std::min_element(rttList.begin(), rttList.end());
        double maxRtt = *std::max_element(rttList.begin(), rttList.end());
        double sumRtt = std::accumulate(rttList.begin(), rttList.end(), 0.0);
        double avgRtt = sumRtt / rttList.size();

        std::cout << "Approximate round trip times in milli-seconds:" << std::endl;
        std::cout << "    Minimum = " << minRtt << "ms, Maximum = " << maxRtt
                  << "ms, Average = " << avgRtt << "ms" << std::endl;
    }

    closesocket(clientSocket);
    WSACleanup();
    return 0;
}