#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>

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

int main()
{
    int choice = 0;
    double a = 0, b = 0;

    cout << "TCP CALCULATOR\n"
         << "1. Addition\n2. Subtraction\n3. Multiplication\n"
         << "4. Division\n5. Sin\n6. Cos\n7. Tan\n"
         << "Enter choice: ";

    if (!(cin >> choice) || choice < 1 || choice > 7) {
        cerr << "Invalid choice.\n";
        return 1;
    }

    cout << (choice <= 4 ? "Enter first number: "
                         : "Enter angle in degrees: ");
    if (!(cin >> a)) {
        cerr << "Invalid number.\n";
        return 1;
    }

    if (choice <= 4) {
        cout << "Enter second number: ";
        if (!(cin >> b)) {
            cerr << "Invalid number.\n";
            return 1;
        }
    }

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
    address.sin_port = htons(8081);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(client, reinterpret_cast<sockaddr*>(&address),
                sizeof(address)) == SOCKET_ERROR) {
        cerr << "Connection failed. Start the server first.\n";
        closesocket(client);
        WSACleanup();
        return 1;
    }

    char status = '\0';
    double result = 0;

    bool success =
        sendAll(client, reinterpret_cast<const char*>(&choice), sizeof(choice)) &&
        sendAll(client, reinterpret_cast<const char*>(&a), sizeof(a)) &&
        (choice > 4 || sendAll(client, reinterpret_cast<const char*>(&b), sizeof(b))) &&
        recvExact(client, &status, sizeof(status)) &&
        (status != '0' || recvExact(client, reinterpret_cast<char*>(&result), sizeof(result)));

    closesocket(client);
    WSACleanup();

    if (!success) {
        cerr << "Could not complete the request.\n";
        return 1;
    }

    switch (status) {
        case '0':
            cout.setf(ios::fixed, ios::floatfield);
            cout.precision(6);
            cout << "Result from server: " << result << '\n';
            break;
        case '1':
            cout << "Error: Division by zero\n";
            break;
        case '2':
            cout << "Error: Tan is undefined\n";
            break;
        default:
            cout << "Invalid operation\n";
            break;
    }

    return 0;
}