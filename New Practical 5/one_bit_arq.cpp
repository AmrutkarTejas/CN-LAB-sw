
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 54002;
const int TIMEOUT = 2000;

// Send UDP packet
void sendPacket(SOCKET sock, sockaddr_in address,
                string packet) {
    sendto(sock, packet.c_str(), (int)packet.length(), 0,
           (sockaddr*)&address, sizeof(address));
}

// Sender: send one frame and wait for ACK
bool sendFrame(SOCKET sock, sockaddr_in server,
               string frame, int seq) {

    char buffer[1024];
    sockaddr_in from{};
    int fromLength = sizeof(from);

    for (int attempt = 1; attempt <= 10; attempt++) {

        cout << "\nSending Frame " << seq
             << " (Attempt " << attempt << ")\n";

        sendPacket(sock, server, frame);

        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(sock, &readSet);

        timeval timeout{};
        timeout.tv_sec = TIMEOUT / 1000;
        timeout.tv_usec = (TIMEOUT % 1000) * 1000;

        int ready = select(0, &readSet, NULL, NULL, &timeout);

        if (ready > 0) {

            int n = recvfrom(sock, buffer, sizeof(buffer) - 1,
                             0, (sockaddr*)&from, &fromLength);

            if (n > 0) {
                buffer[n] = '\0';

                string ack(buffer);

                if (ack == "ACK|" + to_string(seq)) {
                    cout << "ACK " << seq
                         << " received successfully!\n";

                    return true;
                }
            }
        }

        cout << "Timeout! ACK not received.\n";
        cout << "Retransmitting Frame " << seq << "...\n";
    }

    cout << "Maximum retries reached.\n";
    return false;
}

// Sender program
void sender() {

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    string message;

    cout << "Enter message: ";
    getline(cin, message);

    int seq = 0;

    cout << "\n--- SENDER STARTED ---\n";

    for (char ch : message) {

        // Send ASCII value of character
        string frame = "DATA|" + to_string(seq) +
                       "|" + to_string((unsigned char)ch);

        cout << "Character: " << ch << endl;

        if (!sendFrame(sock, server, frame, seq)) {
            cout << "Transmission stopped.\n";
            closesocket(sock);
            WSACleanup();
            return;
        }

        // Alternate between 0 and 1
        seq = 1 - seq;
    }

    // Send termination frame
    string endFrame = "END|" + to_string(seq);

    if (sendFrame(sock, server, endFrame, seq)) {
        cout << "\nAll frames transmitted successfully!\n";
    }

    closesocket(sock);
    WSACleanup();
}

// Receiver program
void receiver() {

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(sock, (sockaddr*)&server,
             sizeof(server)) == SOCKET_ERROR) {

        cout << "Bind failed. Port may already be in use.\n";

        closesocket(sock);
        WSACleanup();
        return;
    }

    cout << "Receiver waiting for sender...\n";

    int expectedSeq = 0;

    bool firstFrame = true;
    string receivedMessage;

    char buffer[1024];

    while (true) {

        sockaddr_in client{};
        int clientLength = sizeof(client);

        int n = recvfrom(sock, buffer, sizeof(buffer) - 1,
                         0, (sockaddr*)&client, &clientLength);

        if (n <= 0) continue;

        buffer[n] = '\0';

        string packet(buffer);

        // Handle termination frame
        if (packet.rfind("END|", 0) == 0) {

            int seq = stoi(packet.substr(4));

            if (seq == expectedSeq) {
                sendPacket(sock, client, "ACK|" + to_string(seq));
                cout << "\nEnd frame received. ACK sent.\n";
                break;
            }

            cout << "Unexpected end frame. Waiting for correct frame.\n";
            continue;
        }

        // Parse DATA|sequence|ASCII
        if (packet.rfind("DATA|", 0) != 0) {
            cout << "Invalid frame received.\n";
            continue;
        }

        size_t separator = packet.find('|', 5);

        if (separator == string::npos) {
            cout << "Invalid frame format.\n";
            continue;
        }

        int seq = stoi(packet.substr(5, separator - 5));
        int ascii = stoi(packet.substr(separator + 1));

        if (seq < 0 || seq > 1 || ascii < 0 || ascii > 127) {
            cout << "Invalid frame values.\n";
            continue;
        }

        cout << "\nFrame " << seq << " received.\n";

        // Simulate loss of the first data frame
        if (firstFrame) {
            cout << "Simulated: First frame dropped!\n";
            firstFrame = false;
            continue;
        }

        if (seq == expectedSeq) {

            char ch = (char)ascii;

            receivedMessage += ch;

            cout << "Accepted character: " << ch << endl;

            sendPacket(sock, client, "ACK|" + to_string(seq));

            cout << "ACK " << seq << " sent.\n";

            expectedSeq = 1 - expectedSeq;
        }
        else {

            cout << "Duplicate frame detected.\n";
            cout << "Discarding duplicate data.\n";

            // Resend ACK for the previously accepted frame
            sendPacket(sock, client, "ACK|" + to_string(seq));

            cout << "ACK " << seq << " resent.\n";
        }
    }

    cout << "\nFinal received message: "
         << receivedMessage << endl;

    closesocket(sock);
    WSACleanup();
}

int main() {

    int choice;

    cout << "===== ONE BIT ARQ =====\n";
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
