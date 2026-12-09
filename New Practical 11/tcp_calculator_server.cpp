#include <iostream>
#include <cmath>
#include <winsock2.h>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

bool sendAll(SOCKET sock, const char* data, int length)
{
    while (length > 0) {
        int sent = send(sock, data, length, 0);
        if (sent <= 0)
            return false;

        data += sent;
        length -= sent;
    }
    return true;
}

bool recvExact(SOCKET sock, char* data, int length)
{
    while (length > 0) {
        int received = recv(sock, data, length, 0);
        if (received <= 0)
            return false;

        data += received;
        length -= received;
    }
    return true;
}

bool serveRequest(SOCKET client)
{
    int choice = 0;
    double a = 0, b = 0, result = 0;

    if (!recvExact(client, reinterpret_cast<char*>(&choice), sizeof(choice)) ||
        !recvExact(client, reinterpret_cast<char*>(&a), sizeof(a))) {
        return false;
    }

    if (choice >= 1 && choice <= 4 &&
        !recvExact(client, reinterpret_cast<char*>(&b), sizeof(b))) {
        return false;
    }

    const double pi = 3.141592653589793;
    const double radians = a * (pi / 180.0);
    char status = '0';

    switch (choice) {
        case 1:
            result = a + b;
            break;
        case 2:
            result = a - b;
            break;
        case 3:
            result = a * b;
            break;
        case 4:
            if (b == 0)
                status = '1';
            else
                result = a / b;
            break;
        case 5:
            result = sin(radians);
            break;
        case 6:
            result = cos(radians);
            break;
        case 7:
            if (fabs(cos(radians)) < 1e-10)
                status = '2';
            else
                result = tan(radians);
            break;
        default:
            status = '3';
            break;
    }

    return sendAll(client, &status, sizeof(status)) &&
           (status != '0' ||
            sendAll(client, reinterpret_cast<const char*>(&result), sizeof(result)));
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
    address.sin_port = htons(8081);
    address.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, reinterpret_cast<sockaddr*>(&address),
             sizeof(address)) == SOCKET_ERROR ||
        listen(server, 1) == SOCKET_ERROR) {
        cerr << "Could not listen on port 8081.\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "Calculator server waiting..." << endl;
    SOCKET client = accept(server, NULL, NULL);

    if (client == INVALID_SOCKET) {
        cerr << "Could not accept the client.\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }

    bool success = serveRequest(client);
    if (success)
        cout << "Response sent.\n";
    else
        cerr << "Could not complete the request.\n";

    closesocket(client);
    closesocket(server);
    WSACleanup();
    return success ? 0 : 1;
}