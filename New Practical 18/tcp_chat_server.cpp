#include <iostream>
#include <winsock2.h>
#include <thread>
#include <vector>
#include <mutex>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

struct ChatClient {
    SOCKET socket;
    int number;
    string pending;
};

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

bool handleReadableClient(ChatClient& sender,
                          const vector<ChatClient>& clients)
{
    char buffer[1024];
    int received = recv(sender.socket, buffer, sizeof(buffer), 0);

    if (received <= 0)
        return false;

    sender.pending.append(buffer, received);

    size_t newline;
    while ((newline = sender.pending.find('\n')) != string::npos) {
        string message = "Client " + to_string(sender.number) + ": "
                         + sender.pending.substr(0, newline + 1);
        sender.pending.erase(0, newline + 1);

        cout << message;

        for (const ChatClient& client : clients) {
            if (client.socket != sender.socket &&
                !sendAll(client.socket, message)) {
                shutdown(client.socket, SD_BOTH);
            }
        }
    }

    return true;
}

int main()
{
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cerr << "Winsock initialization failed.\n";
        return 1;
    }

    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == INVALID_SOCKET) {
        cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(8084);
    address.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, reinterpret_cast<sockaddr*>(&address),
             sizeof(address)) == SOCKET_ERROR ||
        listen(server, 5) == SOCKET_ERROR) {
        cerr << "Could not listen on port 8084.\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "Chat server listening on port 8084." << endl;

    vector<ChatClient> clients;
    int nextNumber = 1;

    while (true) {
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(server, &readable);

        for (const ChatClient& client : clients)
            FD_SET(client.socket, &readable);

        if (select(0, &readable, NULL, NULL, NULL) == SOCKET_ERROR) {
            cerr << "select failed: " << WSAGetLastError() << '\n';
            break;
        }

        for (size_t i = 0; i < clients.size();) {
            ChatClient& client = clients[i];

            if (FD_ISSET(client.socket, &readable) &&
                !handleReadableClient(client, clients)) {
                cout << "Client " << client.number << " disconnected.\n";
                closesocket(client.socket);
                clients.erase(clients.begin() + i);
            } else {
                ++i;
            }
        }

        if (FD_ISSET(server, &readable)) {
            SOCKET socket = accept(server, NULL, NULL);

            if (socket == INVALID_SOCKET) {
                cerr << "accept failed: " << WSAGetLastError() << '\n';
                continue;
            }

            // The listening socket takes one slot in the select set.
            if (clients.size() >= FD_SETSIZE - 1) {
                sendAll(socket, "Server is full.\n");
                closesocket(socket);
            } else if (sendAll(socket, "Welcome to the Chat Server!\n")) {
                cout << "Client " << nextNumber << " connected.\n";
                clients.push_back(ChatClient{socket, nextNumber++, ""});
            } else {
                closesocket(socket);
            }
        }
    }

    for (const ChatClient& client : clients)
        closesocket(client.socket);

    closesocket(server);
    WSACleanup();
    return 1;
}