
#include <iostream>
#include <cmath>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main()
{
    WSADATA wsa;
    SOCKET server, client;
    sockaddr_in address;

    int choice;
    double a, b, result = 0;
    char response[100];

    // Initialize Winsock
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create TCP socket
    server = socket(AF_INET, SOCK_STREAM, 0);

    // Configure server address
    address.sin_family = AF_INET;
    address.sin_port = htons(8081);
    address.sin_addr.s_addr = INADDR_ANY;

    // Bind and listen
    bind(server, (sockaddr*)&address, sizeof(address));
    listen(server, 1);

    cout << "Calculator server waiting..." << endl;

    // Accept client
    client = accept(server, NULL, NULL);

    cout << "Client connected!" << endl;

    // Receive operation choice
    recv(client, (char*)&choice, sizeof(choice), MSG_WAITALL);

    // Receive first number
    recv(client, (char*)&a, sizeof(a), MSG_WAITALL);

    // Receive second number only for arithmetic
    if (choice >= 1 && choice <= 4)
        recv(client, (char*)&b, sizeof(b), MSG_WAITALL);

    // Perform calculation
    switch (choice)
    {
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
            {
                strcpy(response, "Error: Division by zero");
                send(client, response, sizeof(response), 0);
                break;
            }
            result = a / b;
            break;

        case 5:
            result = sin(a * 3.141592653589793 / 180);
            break;

        case 6:
            result = cos(a * 3.141592653589793 / 180);
            break;

        case 7:
            if (fabs(cos(a * 3.141592653589793 / 180)) < 1e-10)
            {
                strcpy(response, "Error: Tan is undefined");
                send(client, response, sizeof(response), 0);
                break;
            }
            result = tan(a * 3.141592653589793 / 180);
            break;

        default:
            strcpy(response, "Invalid operation");
            send(client, response, sizeof(response), 0);
            break;
    }

    if (choice >= 1 && choice <= 7)
    {
        if (choice == 4 && b == 0)
        {
            // Error already sent
        }
        else if (choice == 7 &&
                 fabs(cos(a * 3.141592653589793 / 180)) < 1e-10)
        {
            // Error already sent
        }
        else
        {
            snprintf(response, sizeof(response), "%.6f", result);
            send(client, response, sizeof(response), 0);
        }
    }

    cout << "Calculation completed." << endl;

    closesocket(client);
    closesocket(server);
    WSACleanup();

    return 0;
}
