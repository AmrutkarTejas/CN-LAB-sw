#include <winsock2.h>
#include <fstream>
#include <iostream>

bool recvExact(SOCKET socket, char* buffer, int length)
{
    int total = 0;

    while (total < length) {
        int received = recv(socket, buffer + total, length - total, 0);
        if (received <= 0) {
            return false;
        }
        total += received;
    }

    return true;
}

bool receiveFile(SOCKET client)
{
    // This greeting must match the one in tcp_client.cpp.
    const char greeting[] = "Hello Server! This is TCP communication.";
    char message[sizeof(greeting)] = {};

    if (!recvExact(client, message, sizeof(message) - 1)) {
        std::cerr << "Failed to receive greeting.\n";
        return false;
    }

    std::cout << "Message received: " << message << '\n';

    long long fileSize = 0;
    if (!recvExact(client, reinterpret_cast<char*>(&fileSize), sizeof(fileSize))
        || fileSize < 0) {
        std::cerr << "Failed to receive a valid file size.\n";
        return false;
    }

    std::ofstream outputFile("received_file.txt", std::ios::binary);
    if (!outputFile) {
        std::cerr << "Could not open received_file.txt.\n";
        return false;
    }

    char buffer[1024];
    long long totalReceived = 0;

    while (totalReceived < fileSize) {
        long long remaining = fileSize - totalReceived;
        int bytesToRead = sizeof(buffer);
        if (remaining < bytesToRead) {
            bytesToRead = static_cast<int>(remaining);
        }

        int bytesReceived = recv(client, buffer, bytesToRead, 0);
        if (bytesReceived <= 0) {
            break;
        }

        if (!outputFile.write(buffer, bytesReceived)) {
            std::cerr << "Failed to write the output file.\n";
            return false;
        }

        totalReceived += bytesReceived;
    }

    outputFile.close();
    std::cout << "Received file size: " << totalReceived << " bytes\n";

    if (totalReceived != fileSize || !outputFile) {
        std::cerr << "File transfer incomplete or save failed.\n";
        return false;
    }

    std::cout << "File received successfully!\n";
    return true;
}

int main()
{
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "Winsock initialization failed.\n";
        return 1;
    }

    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == INVALID_SOCKET) {
        std::cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress = {};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, reinterpret_cast<sockaddr*>(&serverAddress),
             sizeof(serverAddress)) == SOCKET_ERROR ||
        listen(server, 1) == SOCKET_ERROR) {
        std::cerr << "Could not listen on port 8080.\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }

    std::cout << "Server waiting for client..." << std::endl;
    SOCKET client = accept(server, NULL, NULL);

    if (client == INVALID_SOCKET) {
        std::cerr << "Failed to accept client connection.\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }

    std::cout << "Client connected!\n";
    bool success = receiveFile(client);

    closesocket(client);
    closesocket(server);
    WSACleanup();
    return success ? 0 : 1;
}