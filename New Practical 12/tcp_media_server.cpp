
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddr, clientAddr;
    int clientSize = sizeof(clientAddr);

    // Initialize Winsock
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8082);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));

    // Listen for client
    listen(serverSocket, 1);

    cout << "Media Server waiting for client..." << endl;

    // Accept connection
    clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientSize);

    cout << "Client connected!" << endl;

    // Receive filename
    char filename[256] = {};
    int nameBytes = recv(clientSocket, filename, sizeof(filename) - 1, 0);

    if (nameBytes <= 0) {
        cout << "Filename not received." << endl;
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    filename[nameBytes] = '\0';

    // Save received media file
    string outputName = "received_" + string(filename);
    ofstream file(outputName, ios::binary);

    if (!file) {
        cout << "Cannot create output file." << endl;
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    char buffer[4096];
    int bytesReceived;
    long long totalBytes = 0;

    cout << "Receiving media file..." << endl;

    while ((bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0) {
        file.write(buffer, bytesReceived);
        totalBytes += bytesReceived;
    }

    file.close();

    cout << "File received successfully!" << endl;
    cout << "Saved as: " << outputName << endl;
    cout << "Total bytes received: " << totalBytes << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}