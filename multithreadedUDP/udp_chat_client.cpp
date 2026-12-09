#include <iostream>
#include <winsock2.h>
#include <thread>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

struct ReceiverArgs {
    SOCKET socket;
    HANDLE stopEvent;
};

DWORD WINAPI receiveMessages(LPVOID argument)
{
    const ReceiverArgs& args = *static_cast<const ReceiverArgs*>(argument);
    char buffer[2048];

    while (WaitForSingleObject(args.stopEvent, 0) == WAIT_TIMEOUT) {
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(args.socket, &readable);

        // Check for an exit request at least every 200 ms.
        timeval timeout = {};
        timeout.tv_usec = 200000;

        int ready = select(0, &readable, NULL, NULL, &timeout);
        if (ready == SOCKET_ERROR) {
            cerr << "\nCould not check for incoming messages.\n";
            break;
        }
        if (ready == 0)
            continue;

        int received = recv(args.socket, buffer, sizeof(buffer), 0);
        if (received == SOCKET_ERROR) {
            int error = WSAGetLastError();
            if (error == WSAECONNRESET || error == WSAEMSGSIZE)
                continue;

            cerr << "\nReceive failed with error " << error << '\n';
            break;
        }

        if (received > 0) {
            cout << '\n' << string(buffer, received)
                 << "\nYou: " << flush;
        }
    }

    return 0;
}

int main()
{
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cerr << "Winsock initialization failed.\n";
        return 1;
    }

    SOCKET client = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (client == INVALID_SOCKET) {
        cerr << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in server = {};
    server.sin_family = AF_INET;
    server.sin_port = htons(8085);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    // For UDP, connect sets the default peer for send() and recv().
    if (connect(client, reinterpret_cast<sockaddr*>(&server),
                sizeof(server)) == SOCKET_ERROR ||
        send(client, "", 0, 0) == SOCKET_ERROR) {
        cerr << "Could not set up the UDP socket.\n";
        closesocket(client);
        WSACleanup();
        return 1;
    }

    HANDLE stopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (stopEvent == NULL) {
        cerr << "Could not create the receiver stop event.\n";
        closesocket(client);
        WSACleanup();
        return 1;
    }

    ReceiverArgs args = {client, stopEvent};
    HANDLE receiver = CreateThread(NULL, 0, receiveMessages, &args, 0, NULL);
    if (receiver == NULL) {
        cerr << "Could not start the receiver thread.\n";
        CloseHandle(stopEvent);
        closesocket(client);
        WSACleanup();
        return 1;
    }

    cout << "UDP chat on port 8085. Type exit to close.\n";

    string message;
    while (true) {
        cout << "You: " << flush;
        if (!getline(cin, message) || message == "exit")
            break;

        if (message.empty())
            continue;

        if (message.size() > 1024) {
            cerr << "Message is too long. Maximum size is 1024 bytes.\n";
            continue;
        }

        if (send(client, message.c_str(),
                 static_cast<int>(message.size()), 0) == SOCKET_ERROR) {
            cerr << "Message sending failed.\n";
            break;
        }
    }

    SetEvent(stopEvent);
    WaitForSingleObject(receiver, INFINITE);
    CloseHandle(receiver);
    CloseHandle(stopEvent);
    closesocket(client);
    WSACleanup();
    return 0;
}