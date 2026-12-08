
#include <iostream>
#include <winsock2.h>
#include <thread>
#include <vector>
#include <mutex>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

struct Client {
    sockaddr_in address;
};

vector<Client> clients;
mutex clientsMutex;

bool sameClient(const sockaddr_in& a, const sockaddr_in& b) {
    return a.sin_addr.s_addr == b.sin_addr.s_addr &&
           a.sin_port == b.sin_port;
}

void receiveMessages(SOCKET serverSocket) {
    char buffer[1024];

    while (true) {
        sockaddr_in clientAddr;
        int addrSize = sizeof(clientAddr);

        int bytesReceived = recvfrom(
            serverSocket, buffer, sizeof(buffer), 0,
            (sockaddr*)&clientAddr, &addrSize
        );

        if (bytesReceived == SOCKET_ERROR) {
            continue;
        }

        string message(buffer, bytesReceived);

        cout << "Client: " << message << endl;

        {
            lock_guard<mutex> lock(clientsMutex);

            bool found = false;

            for (const Client& client : clients) {
                if (sameClient(client.address, clientAddr)) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                clients.push_back({clientAddr});
                cout << "New client registered!" << endl;
            }

            string response = "Client: " + message;

            for (const Client& client : clients) {
                if (!sameClient(client.address, clientAddr)) {
                    sendto(
                        serverSocket,
                        response.c_str(),
                        (int)response.length(),
                        0,
                        (sockaddr*)&client.address,
                        sizeof(client.address)
                    );
                }
            }
        }
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8085);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Binding failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "UDP Chat Server Started!" << endl;
    cout << "Waiting for messages..." << endl;

    thread receiver(receiveMessages, serverSocket);
    receiver.join();

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
