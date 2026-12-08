
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddr;

    // Initialize Winsock
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8082);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to Media Server!" << endl;

    // Enter media filename
    string filename;
    cout << "Enter media filename (example: sample.mp3): ";
    cin >> filename;

    // Open media file
    ifstream file(filename, ios::binary);

    if (!file) {
        cout << "File not found!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Send filename
    send(clientSocket, filename.c_str(), (int)filename.length(), 0);

    // Send file data
    char buffer[4096];
    long long totalBytes = 0;

    cout << "Sending media file..." << endl;

    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
        int bytesRead = (int)file.gcount();
        int totalSent = 0;

        while (totalSent < bytesRead) {
            int sent = send(clientSocket, buffer + totalSent,
                            bytesRead - totalSent, 0);

            if (sent == SOCKET_ERROR || sent == 0) {
                cout << "Error sending file!" << endl;
                file.close();
                closesocket(clientSocket);
                WSACleanup();
                return 1;
            }

            totalSent += sent;
        }

        totalBytes += bytesRead;
    }

    cout << "File sent successfully!" << endl;
    cout << "Total bytes sent: " << totalBytes << endl;

    file.close();

    // Signal end of file
    shutdown(clientSocket, SD_SEND);

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
