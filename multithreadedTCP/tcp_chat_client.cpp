#include <iostream>
#include <winsock2.h>
#include <thread>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

bool sendAll(SOCKET socket, const string& text)
{
    size_t total = 0;

    while (total < text.size()) {
        int sent = send(socket, text.c_str() + total,
                        static_cast<int>(text.size() - total), 0);
        if (sent <= 0)
            return false;

        total += sent;
    }

    return true;
}

DWORD WINAPI receiveMessages(LPVOID argument)
{
    SOCKET socket = *static_cast<SOCKET*>(argument);
    char buffer[1024];
    string pending;

    while (true) {
        int received = recv(socket, buffer, sizeof(buffer), 0);
        if (received <= 0)
            break;

        pending.append(buffer, received);

        size_t newline;
        while ((newline = pending.find('\n')) != string::npos) {
            cout << '\n' << pending.substr(0, newline)
                 << "\nYou: " << flush;
            pending.erase(0, newline + 1);
        }
    }

    cout << "\nChat connection closed.\n";
    return 0;
}

int main()
{
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cerr << "Winsock initialization failed.\n";
        return 1;
    }

    SOCKET client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (client == INVALID_SOCKET) {
        cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(8084);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(client, reinterpret_cast<sockaddr*>(&address),
                sizeof(address)) == SOCKET_ERROR) {
        cerr << "Connection failed. Start the server first.\n";
        closesocket(client);
        WSACleanup();
        return 1;
    }

    HANDLE receiver = CreateThread(NULL, 0, receiveMessages, &client, 0, NULL);
    if (receiver == NULL) {
        cerr << "Could not start the receiver thread.\n";
        closesocket(client);
        WSACleanup();
        return 1;
    }

    string message;
    while (cout << "You: " << flush, getline(cin, message)) {
        if (message == "exit")
            break;

        message += '\n';
        if (!sendAll(client, message)) {
            cerr << "Message sending failed.\n";
            break;
        }
    }

    shutdown(client, SD_BOTH);
    WaitForSingleObject(receiver, INFINITE);
    CloseHandle(receiver);
    closesocket(client);
    WSACleanup();
    return 0;
}