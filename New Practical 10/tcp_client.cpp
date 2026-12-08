
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main()
{
    WSADATA wsa;
    SOCKET client;
    sockaddr_in serverAddress;

    // Initialize Winsock
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create TCP socket
    client = socket(AF_INET, SOCK_STREAM, 0);

    // Configure server address
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &serverAddress.sin_addr);

    // Connect to server
    if (connect(client, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Connection failed!" << endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!" << endl;

    // Send hello message
    string message = "Hello Server! This is TCP communication.";

    send(client, message.c_str(), message.length(), 0);

    cout << "Hello message sent!" << endl;

    // Open file
    ifstream inputFile("sample.txt", ios::binary);

    if (!inputFile)
    {
        cout << "File not found!" << endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    // Find file size
    inputFile.seekg(0, ios::end);
    long long fileSize = inputFile.tellg();
    inputFile.seekg(0, ios::beg);

    // Send file size
    send(client, (char*)&fileSize, sizeof(fileSize), 0);

    // Send file contents
    char buffer[1024];

    while (inputFile.read(buffer, sizeof(buffer)) || inputFile.gcount() > 0)
    {
        int bytesToSend = inputFile.gcount();
        int totalSent = 0;

        while (totalSent < bytesToSend)
        {
            int sent = send(client, buffer + totalSent,
                            bytesToSend - totalSent, 0);

            if (sent <= 0)
            {
                cout << "File sending failed!" << endl;
                inputFile.close();
                closesocket(client);
                WSACleanup();
                return 1;
            }

            totalSent += sent;
        }
    }

    inputFile.close();

    cout << "File sent successfully!" << endl;

    closesocket(client);
    WSACleanup();

    return 0;
}
