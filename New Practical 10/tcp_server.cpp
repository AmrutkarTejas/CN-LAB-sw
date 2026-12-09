
#include <iostream>
#include <fstream>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main()
{
    WSADATA wsa;
    SOCKET server, client;
    sockaddr_in serverAddress;

    // Initialize Winsock
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create TCP socket
    server = socket(AF_INET, SOCK_STREAM, 0);

    // Configure server address
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    bind(server, (sockaddr*)&serverAddress, sizeof(serverAddress));

    // Listen for client
    listen(server, 1);

    cout << "Server waiting for client..." << endl;

    // Accept client connection
    client = accept(server, NULL, NULL);

    cout << "Client connected!" << endl;

    // Receive hello message
        // Read exactly the requested number of bytes from TCP.
    auto recvExact = [client](char* buffer, int length) {
        int total = 0;
        while (total < length) {
            int received = recv(client, buffer + total, length - total, 0);
            if (received <= 0)
                return false;

            total += received;
        }
        return true;
    };

    // Read exactly the number of bytes sent by the client's greeting.
    const char greeting[] = "Hello Server! This is TCP communication.";
    char message[sizeof(greeting)] = {};

    long long fileSize = 0;
    if (!recvExact(message, sizeof(message) - 1) ||
        !recvExact(reinterpret_cast<char*>(&fileSize), sizeof(fileSize)) ||
        fileSize < 0)
    {
        cout << "Failed to receive greeting or file size!" << endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "Message received: " << message << endl;

    // Receive file
    ofstream outputFile("received_file.txt", ios::binary);

    char buffer[1024];
    long long totalReceived = 0;

    while (totalReceived < fileSize)
    {
        int bytesReceived = recv(client, buffer,
            min((long long)sizeof(buffer), fileSize - totalReceived), 0);

        if (bytesReceived <= 0)
            break;

        outputFile.write(buffer, bytesReceived);
        totalReceived += bytesReceived;
    }

    outputFile.close();

    if (totalReceived == fileSize)
        cout << "File received successfully!" << endl;
    else
        cout << "File transfer incomplete!" << endl;

    cout << "Received file size: " << totalReceived << " bytes" << endl;

    closesocket(client);
    closesocket(server);
    WSACleanup();

    return 0;
}
