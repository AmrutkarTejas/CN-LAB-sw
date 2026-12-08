
#include <iostream>
#include <winsock2.h>
#include <thread>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

SOCKET clientSocket;
sockaddr_in serverAddr;

void receiveMessages() {
    char buffer[1024];

    while (true) {
        sockaddr_in senderAddr;
        int senderSize = sizeof(senderAddr);

        int bytesReceived = recvfrom(
            clientSocket,
            buffer,
            sizeof(buffer),
            0,
            (sockaddr*)&senderAddr,
            &senderSize
        );

        if (bytesReceived == SOCKET_ERROR) {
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

    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8085);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    cout << "Connected to UDP Chat Server!" << endl;
    cout << "Type exit to close the chat." << endl;

    thread receiver(receiveMessages);

    string message;

    while (true) {
        cout << "You: ";
        getline(cin, message);

        if (message == "exit") {
            break;
        }

        int sent = sendto(
            clientSocket,
            message.c_str(),
            (int)message.length(),
            0,
            (sockaddr*)&serverAddr,
            sizeof(serverAddr)
        );

        if (sent == SOCKET_ERROR) {
            cout << "Message sending failed!" << endl;
            break;
        }
    }

    closesocket(clientSocket);
    receiver.join();

    WSACleanup();

    return 0;
}
