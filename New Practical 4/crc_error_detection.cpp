
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 54001;
const string GENERATOR = "100000111";

// XOR division for CRC
string calculateCRC(string data) {
    string temp = data;

    for (int i = 0; i <= (int)temp.length() -
                         (int)GENERATOR.length(); i++) {

        if (temp[i] == '1') {
            for (int j = 0; j < (int)GENERATOR.length(); j++) {
                temp[i + j] =
                    (temp[i + j] == GENERATOR[j]) ? '0' : '1';
            }
        }
    }

    return temp.substr(temp.length() - 8);
}

// Generate CRC codeword
string encodeCRC(char ch) {
    string data = "";

    int value = (unsigned char)ch;

    // Convert character into 8-bit binary
    for (int i = 7; i >= 0; i--) {
        data += ((value >> i) & 1) ? '1' : '0';
    }

    // Append 8 zero bits
    string appended = data + "00000000";

    // Calculate CRC remainder
    string remainder = calculateCRC(appended);

    return data + remainder;
}

// Verify received codeword
bool verifyCRC(string codeword) {
    string remainder = calculateCRC(codeword);

    cout << "CRC Remainder: " << remainder << endl;

    return remainder == "00000000";
}

// Convert 8-bit binary to character
char binaryToChar(string data) {
    int value = 0;

    for (char bit : data) {
        value = value * 2 + (bit - '0');
    }

    return (char)value;
}

// Send complete data
bool sendAll(SOCKET sock, const string& data) {
    int total = 0;

    while (total < (int)data.size()) {
        int n = send(sock, data.c_str() + total,
                     (int)data.size() - total, 0);

        if (n <= 0) return false;

        total += n;
    }

    return true;
}

// Receive one line
bool receiveLine(SOCKET sock, string& line) {
    line.clear();
    char ch;

    while (true) {
        int n = recv(sock, &ch, 1, 0);

        if (n <= 0) return false;

        if (ch == '\n') return true;

        line += ch;
    }
}

// Receiver program
void receiver() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Bind failed. Port may be in use.\n";
        closesocket(serverSocket);
        WSACleanup();
        return;
    }

    listen(serverSocket, 1);

    cout << "Receiver waiting for sender...\n";

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return;
    }

    cout << "Sender connected successfully!\n\n";

    string codeword;
    string receivedMessage;

    while (receiveLine(clientSocket, codeword)) {

        if (codeword == "END") break;

        if (codeword.length() != 16) {
            cout << "Invalid codeword received.\n\n";
            continue;
        }

        bool validBits = true;

        for (char bit : codeword) {
            if (bit != '0' && bit != '1') {
                validBits = false;
                break;
            }
        }

        if (!validBits) {
            cout << "Invalid binary data received.\n\n";
            continue;
        }

        cout << "Received Codeword: " << codeword << endl;

        if (verifyCRC(codeword)) {
            cout << "Result: No error detected.\n";

            char ch = binaryToChar(codeword.substr(0, 8));

            receivedMessage += ch;

            cout << "Received Character: " << ch << endl;
        }
        else {
            cout << "Result: ERROR DETECTED!\n";
            cout << "Character rejected.\n";
        }

        cout << "-------------------------\n";
    }

    cout << "\nFinal valid received message: "
         << receivedMessage << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();
}

// Sender program
void sender() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Connection failed. Start receiver first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return;
    }

    cout << "Connected to receiver!\n";

    string message;

    cout << "Enter message: ";
    getline(cin, message);

    char choice;

    cout << "Introduce error in first character? (y/n): ";
    cin >> choice;

    bool injectError = (choice == 'y' || choice == 'Y');

    cout << "\n--- SENDER CRC ENCODING ---\n";

    bool first = true;

    for (char ch : message) {

        string codeword = encodeCRC(ch);

        cout << "Character: " << ch
             << " | Codeword: " << codeword << endl;

        // Intentionally change one bit
        if (first && injectError) {
            codeword[3] =
                (codeword[3] == '0') ? '1' : '0';

            cout << "Modified Codeword: "
                 << codeword << " (error introduced)\n";
        }

        if (!sendAll(clientSocket, codeword + "\n")) {
            cout << "Transmission failed.\n";
            break;
        }

        first = false;
    }

    sendAll(clientSocket, "END\n");

    cout << "\nTransmission completed.\n";

    closesocket(clientSocket);
    WSACleanup();
}

int main() {
    int choice;

    cout << "===== CRC ERROR DETECTION =====\n";
    cout << "1. Sender\n";
    cout << "2. Receiver\n";
    cout << "Enter choice: ";

    cin >> choice;
    cin.ignore();

    if (choice == 1) {
        sender();
    }
    else if (choice == 2) {
        receiver();
    }
    else {
        cout << "Invalid choice.\n";
    }

    return 0;
}
