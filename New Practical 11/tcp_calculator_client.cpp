
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main()
{
    WSADATA wsa;
    SOCKET client;
    sockaddr_in address;

    int choice;
    double a, b = 0;
    char response[100] = {0};

    // Initialize Winsock
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create socket
    client = socket(AF_INET, SOCK_STREAM, 0);

    // Configure server address
    address.sin_family = AF_INET;
    address.sin_port = htons(8081);
    inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);

    // Connect to server
    if (connect(client, (sockaddr*)&address,
                sizeof(address)) == SOCKET_ERROR)
    {
        cout << "Connection failed!" << endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    cout << "\nTCP CALCULATOR\n";
    cout << "1. Addition\n";
    cout << "2. Subtraction\n";
    cout << "3. Multiplication\n";
    cout << "4. Division\n";
    cout << "5. Sin\n";
    cout << "6. Cos\n";
    cout << "7. Tan\n";

    cout << "\nEnter choice: ";
    cin >> choice;

    if (choice < 1 || choice > 7)
    {
        cout << "Invalid choice!" << endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    cout << "Enter first number (or angle in degrees): ";
    cin >> a;

    if (choice >= 1 && choice <= 4)
    {
        cout << "Enter second number: ";
        cin >> b;
    }

    // Send operation and numbers
    send(client, (char*)&choice, sizeof(choice), 0);
    send(client, (char*)&a, sizeof(a), 0);

    if (choice >= 1 && choice <= 4)
        send(client, (char*)&b, sizeof(b), 0);

    // Receive result
    recv(client, response, sizeof(response), MSG_WAITALL);

    cout << "\nResult from server: " << response << endl;

    closesocket(client);
    WSACleanup();

    return 0;
}
