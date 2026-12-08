
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 54003;
const int WINDOW_SIZE = 4;
const int TIMEOUT = 2000;

// Send UDP packet
void sendPacket(SOCKET sock, sockaddr_in address,
                const string& packet) {
    sendto(sock, packet.c_str(), (int)packet.size(), 0,
           (sockaddr*)&address, sizeof(address));
}

// Receive ACK with timeout
bool receiveACK(SOCKET sock, int& ack) {
    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(sock, &readSet);

    timeval timeout{};
    timeout.tv_sec = TIMEOUT / 1000;
    timeout.tv_usec = (TIMEOUT % 1000) * 1000;

    int ready = select(0, &readSet, NULL, NULL, &timeout);

    if (ready <= 0) return false;

    char buffer[1024];

    int n = recvfrom(sock, buffer, sizeof(buffer) - 1,
                     0, NULL, NULL);

    if (n <= 0) return false;

    buffer[n] = '\0';

    string response(buffer);

    if (response.rfind("ACK|", 0) != 0)
        return false;

    try {
        ack = stoi(response.substr(4));
    }
    catch (...) {
        return false;
    }

    return true;
}

// Sender program
void sender() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(PORT);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    string message;

    cout << "Enter message: ";
    getline(cin, message);

    int totalFrames = (int)message.length();

    int base = 0;
    int nextSeq = 0;

    cout << "\n--- GO-BACK-N SENDER ---\n";
    cout << "Window Size: " << WINDOW_SIZE << endl;

    // Send frames using sliding window
    while (base < totalFrames) {

        // Fill available window
        while (nextSeq < base + WINDOW_SIZE &&
               nextSeq < totalFrames) {

            string frame = "DATA|" +
                           to_string(nextSeq) + "|" +
                           to_string((unsigned char)message[nextSeq]);

            cout << "\nSending Frame " << nextSeq << endl;

            sendPacket(sock, receiver, frame);

            nextSeq++;
        }

        int ack;

        cout << "\nWaiting for cumulative ACK...\n";

        if (receiveACK(sock, ack)) {

            if (ack >= base && ack < nextSeq) {

                cout << "ACK " << ack << " received.\n";

                base = ack + 1;

                cout << "Window base updated to: "
                     << base << endl;
            }
            else {
                cout << "Duplicate or invalid ACK: "
                     << ack << endl;
            }
        }
        else {

            cout << "\nTIMEOUT! No ACK received.\n";
            cout << "Go-Back-N: Retransmitting all outstanding frames.\n";

            // Retransmit all unacknowledged frames
            for (int i = base; i < nextSeq; i++) {

                string frame = "DATA|" +
                               to_string(i) + "|" +
                               to_string((unsigned char)message[i]);

                cout << "Retransmitting Frame "
                     << i << endl;

                sendPacket(sock, receiver, frame);
            }
        }
    }

    cout << "\nAll data frames acknowledged!\n";

    // Send end frame and wait for its acknowledgement
    bool completed = false;

    for (int attempt = 1; attempt <= 10; attempt++) {

        cout << "Sending END frame. Attempt "
             << attempt << endl;

        sendPacket(sock, receiver,
                   "END|" + to_string(totalFrames));

        int ack;

        if (receiveACK(sock, ack) && ack == totalFrames) {
            cout << "Final ACK received!\n";
            completed = true;
            break;
        }

        cout << "Final ACK timeout. Retrying...\n";
    }

    if (completed)
        cout << "\nTransmission completed successfully!\n";
    else
        cout << "\nFinal acknowledgement failed.\n";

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

    cout << "Go-Back-N Receiver waiting for sender...\n";

    int expectedSeq = 0;
    bool dropFirst = true;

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

        // Handle END frame
        if (packet.rfind("END|", 0) == 0) {

            int total = stoi(packet.substr(4));

            if (total == expectedSeq) {

                cout << "\nAll frames received.\n";

                sendPacket(sock, client,
                           "ACK|" + to_string(total));

                cout << "Final ACK sent.\n";
                break;
            }

            cout << "END received before all frames.\n";

            sendPacket(sock, client,
                       "ACK|" + to_string(expectedSeq - 1));

            continue;
        }

        // Check DATA frame format
        if (packet.rfind("DATA|", 0) != 0) {
            cout << "Invalid frame received.\n";
            continue;
        }

        size_t separator = packet.find('|', 5);

        if (separator == string::npos) {
            cout << "Invalid frame format.\n";
            continue;
        }

        int seq, ascii;

        try {
            seq = stoi(packet.substr(5, separator - 5));
            ascii = stoi(packet.substr(separator + 1));
        }
        catch (...) {
            cout << "Invalid frame values.\n";
            continue;
        }

        if (seq < 0 || ascii < 0 || ascii > 127) {
            cout << "Invalid frame values.\n";
            continue;
        }

        cout << "\nFrame " << seq << " received.\n";

        // Simulate first frame loss
        if (dropFirst && seq == 0) {

            cout << "Simulated: Frame 0 dropped!\n";

            dropFirst = false;
            continue;
        }

        if (seq == expectedSeq) {

            char ch = (char)ascii;

            receivedMessage += ch;

            cout << "Frame accepted: " << seq << endl;
            cout << "Character: " << ch << endl;

            expectedSeq++;

            // Send cumulative ACK
            sendPacket(sock, client,
                       "ACK|" + to_string(seq));

            cout << "Cumulative ACK " << seq
                 << " sent.\n";
        }
        else {

            cout << "Out-of-order frame or duplicate detected.\n";
            cout << "Frame discarded.\n";

            // Repeat last correctly received ACK
            sendPacket(sock, client,
                       "ACK|" + to_string(expectedSeq - 1));

            cout << "ACK " << expectedSeq - 1
                 << " resent.\n";
        }
    }

    cout << "\nFinal received message: "
         << receivedMessage << endl;

    closesocket(sock);
    WSACleanup();
}

int main() {
    int choice;

    cout << "===== GO-BACK-N SLIDING WINDOW =====\n";
    cout << "1. Sender\n";
    cout << "2. Receiver\n";
    cout << "Enter choice: ";

    cin >> choice;
    cin.ignore();

    if (choice == 1)
        sender();
    else if (choice == 2)
        receiver();
    else
        cout << "Invalid choice.\n";

    return 0;
}
