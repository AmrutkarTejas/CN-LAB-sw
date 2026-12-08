
#include <iostream>
#include <winsock2.h>
#include <thread>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

SOCKET clientSocket;

void receiveMessages() {
    char buffer[1024];

    while (true) {
        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);

        if (bytesReceived <= 0) {
            cout << "\nDisconnected from server." << endl;
            break;
        }

        cout << "\n" << string(buffer, bytesReceived) << endl;
        cout << "You: ";
        cout.flush();
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8084);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to Chat Server!" << endl;

    thread receiver(receiveMessages);

    string message;

    while (true) {
        cout << "You: ";
        getline(cin, message);

        if (message == "exit") {
            break;
        }

        message += "\n";

        if (send(clientSocket, message.c_str(), (int)message.length(), 0) == SOCKET_ERROR) {
            cout << "Message sending failed!" << endl;
            break;
        }
    }

    shutdown(clientSocket, SD_BOTH);
    closesocket(clientSocket);

    receiver.join();

    WSACleanup();

    return 0;
}
