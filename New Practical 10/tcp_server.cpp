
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
    char message[1024] = {0};

    int bytes = recv(client, message, sizeof(message) - 1, 0);

    if (bytes > 0)
    {
        message[bytes] = '\0';
        cout << "Message received: " << message << endl;
    }

    // Receive file size
    long long fileSize;
    int received = recv(client, (char*)&fileSize, sizeof(fileSize), MSG_WAITALL);

    if (received != sizeof(fileSize))
    {
        cout << "File size reception failed!" << endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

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
