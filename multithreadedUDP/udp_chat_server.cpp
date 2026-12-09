#include <iostream>
#include <winsock2.h>
#include <thread>
#include <vector>
#include <mutex>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

bool sameClient(const sockaddr_in& a, const sockaddr_in& b)
{
    return a.sin_addr.s_addr == b.sin_addr.s_addr &&
           a.sin_port == b.sin_port;
}

int main()
{
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cerr << "Winsock initialization failed.\n";
        return 1;
    }

    SOCKET server = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (server == INVALID_SOCKET) {
        cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(8085);
    address.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, reinterpret_cast<sockaddr*>(&address),
             sizeof(address)) == SOCKET_ERROR) {
        cerr << "Could not bind to port 8085.\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "UDP chat server listening on port 8085." << endl;

    vector<sockaddr_in> clients;
    char buffer[1024];

    while (true) {
        sockaddr_in sender = {};
        int senderSize = sizeof(sender);

        int received = recvfrom(
            server, buffer, sizeof(buffer), 0,
            reinterpret_cast<sockaddr*>(&sender), &senderSize
        );

        if (received == SOCKET_ERROR) {
            int error = WSAGetLastError();
            if (error == WSAEMSGSIZE || error == WSAECONNRESET)
                continue;

            cerr << "Receive failed with error " << error << '\n';
            break;
        }

        bool knownClient = false;
        for (const sockaddr_in& client : clients) {
            if (sameClient(client, sender)) {
                knownClient = true;
                break;
            }
        }

        if (!knownClient) {
            clients.push_back(sender);
            cout << "New client registered." << endl;
        }

        // An empty UDP datagram is the registration message.
        if (received == 0)
            continue;

        string message = "Client: " + string(buffer, received);
        cout << message << endl;

        for (const sockaddr_in& client : clients) {
            if (sameClient(client, sender))
                continue;

            if (sendto(server, message.c_str(),
                       static_cast<int>(message.size()), 0,
                       reinterpret_cast<const sockaddr*>(&client),
                       sizeof(client)) == SOCKET_ERROR) {
                cerr << "Could not forward message to a client.\n";
            }
        }
    }

    closesocket(server);
    WSACleanup();
    return 1;
}