
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 54000;

// Send all bytes, even if send() sends only part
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

// Receive one line from TCP connection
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

// Convert character into 7-bit Hamming code
string encodeHamming(char ch) {
    int bits[12] = {0};

    int dataPositions[] = {3, 5, 6, 7, 9, 10, 11};

    int ascii = (unsigned char)ch;

    // Place 7 data bits
    for (int i = 6; i >= 0; i--) {
        bits[dataPositions[6 - i]] = (ascii >> i) & 1;
    }

    // Calculate even parity bits
    int parityPositions[] = {1, 2, 4, 8};

    for (int p : parityPositions) {
        int parity = 0;

        for (int i = 1; i <= 11; i++) {
            if ((i & p) && i != p) {
                parity ^= bits[i];
            }
        }

        bits[p] = parity;
    }

    string result = "";

    for (int i = 1; i <= 11; i++) {
        result += char('0' + bits[i]);
    }

    return result;
}

// Detect and correct one-bit error
char decodeHamming(string code) {
    int bits[12] = {0};

    for (int i = 1; i <= 11; i++) {
        bits[i] = code[i - 1] - '0';
    }

    int syndrome = 0;

    int parityPositions[] = {1, 2, 4, 8};

    for (int p : parityPositions) {
        int parity = 0;

        for (int i = 1; i <= 11; i++) {
            if (i & p) {
                parity ^= bits[i];
            }
        }

        if (parity != 0) {
            syndrome += p;
        }
    }

    cout << "Received codeword: " << code << endl;

    if (syndrome != 0) {
        cout << "Error detected at position: "
             << syndrome << endl;

        // Correct the incorrect bit
        bits[syndrome] ^= 1;

        cout << "Corrected codeword: ";

        for (int i = 1; i <= 11; i++) {
            cout << bits[i];
        }

        cout << endl;
    } else {
        cout << "No error detected." << endl;
    }

    // Extract original 7 data bits
    int dataPositions[] = {3, 5, 6, 7, 9, 10, 11};

    int ascii = 0;

    for (int p : dataPositions) {
        ascii = (ascii << 1) | bits[p];
    }

    return (char)ascii;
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
        cout << "Bind failed. Port may already be in use.\n";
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

    cout << "\nSender connected successfully!\n\n";

    string receivedMessage;
    string code;

    while (receiveLine(clientSocket, code)) {
        if (code == "END") break;

        if (code.length() != 11) {
            cout << "Invalid codeword received.\n";
            continue;
        }

        bool valid = true;

        for (char c : code) {
            if (c != '0' && c != '1') {
                valid = false;
                break;
            }
        }

        if (!valid) {
            cout << "Invalid binary data received.\n";
            continue;
        }

        char original = decodeHamming(code);

        receivedMessage += original;

        cout << "Recovered character: " << original << "\n\n";
    }

    cout << "Final received message: "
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

    cout << "Introduce a single-bit error in first character? (y/n): ";
    cin >> choice;

    bool injectError = (choice == 'y' || choice == 'Y');

    cout << "\n--- SENDER ENCODING ---\n";

    bool first = true;

    for (char ch : message) {
        string code = encodeHamming(ch);

        cout << "Character: " << ch
             << " | Hamming Code: " << code << endl;

        // Demonstrate transmission error
        if (first && injectError) {
            code[5] = (code[5] == '0') ? '1' : '0';

            cout << "Modified codeword: " << code
                 << " (error introduced)\n";
        }

        if (!sendAll(clientSocket, code + "\n")) {
            cout << "Transmission failed.\n";
            break;
        }

        first = false;
    }

    sendAll(clientSocket, "END\n");

    cout << "\nMessage transmission completed.\n";

    closesocket(clientSocket);
    WSACleanup();
}

int main() {
    int choice;

    cout << "===== HAMMING CODE =====\n";
    cout << "1. Sender\n";
    cout << "2. Receiver\n";
    cout << "Enter choice: ";

    cin >> choice;
    cin.ignore();

    if (choice == 1) {
        sender();
    } else if (choice == 2) {
        receiver();
    } else {
        cout << "Invalid choice.\n";
    }

    return 0;
}
