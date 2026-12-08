
#include <iostream>
#include <winsock2.h>
#include <thread>
#include <vector>
#include <mutex>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

vector<SOCKET> clients;
mutex clientsMutex;

void broadcastMessage(const string& message, SOCKET sender) {
    lock_guard<mutex> lock(clientsMutex);

    for (SOCKET client : clients) {
        if (client != sender) {
            send(client, message.c_str(), (int)message.length(), 0);
        }
    }
}

void handleClient(SOCKET clientSocket, int clientNumber) {
    char buffer[1024];

    cout << "Client " << clientNumber << " connected!" << endl;

    string welcome = "Welcome to the Chat Server!\n";
    send(clientSocket, welcome.c_str(), (int)welcome.length(), 0);

    while (true) {
        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);

        if (bytesReceived <= 0) {
            cout << "Client " << clientNumber << " disconnected." << endl;
            break;
        }

        string message(buffer, bytesReceived);

        cout << "Client " << clientNumber << ": " << message << endl;

        broadcastMessage(
            "Client " + to_string(clientNumber) + ": " + message,
            clientSocket
        );
    }

    {
        lock_guard<mutex> lock(clientsMutex);
        for (auto it = clients.begin(); it != clients.end(); ++it) {
            if (*it == clientSocket) {
                clients.erase(it);
                break;
            }
        }
    }

    closesocket(clientSocket);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8084);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));

    listen(serverSocket, 5);

    cout << "TCP Chat Server Started!" << endl;
    cout << "Waiting for clients..." << endl;

    int clientNumber = 0;

    while (true) {
        SOCKET clientSocket = accept(serverSocket, NULL, NULL);

        if (clientSocket == INVALID_SOCKET) {
            continue;
        }

        clientNumber++;

        {
            lock_guard<mutex> lock(clientsMutex);
            clients.push_back(clientSocket);
        }

        thread clientThread(handleClient, clientSocket, clientNumber);
        clientThread.detach();
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
