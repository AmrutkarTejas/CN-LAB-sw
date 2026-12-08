
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 54004;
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

    if (ready <= 0)
        return false;

    char buffer[1024];

    int n = recvfrom(sock, buffer, sizeof(buffer) - 1,
                     0, NULL, NULL);

    if (n <= 0)
        return false;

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

    vector<bool> acknowledged(totalFrames, false);

    int base = 0;
    int nextSeq = 0;

    cout << "\n--- SELECTIVE REPEAT SENDER ---\n";
    cout << "Window Size: " << WINDOW_SIZE << endl;

    while (base < totalFrames) {

        // Send new frames within the window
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

        cout << "\nWaiting for individual ACK...\n";

        if (receiveACK(sock, ack)) {

            if (ack >= 0 && ack < totalFrames) {

                if (!acknowledged[ack]) {
                    acknowledged[ack] = true;

                    cout << "ACK " << ack
                         << " received successfully!\n";
                }
                else {
                    cout << "Duplicate ACK " << ack << endl;
                }
            }

        } else {

            cout << "\nTIMEOUT! Retransmitting only unacknowledged frames.\n";

            // Selective retransmission
            for (int i = base; i < nextSeq; i++) {

                if (!acknowledged[i]) {

                    string frame = "DATA|" +
                        to_string(i) + "|" +
                        to_string((unsigned char)message[i]);

                    cout << "Retransmitting Frame "
                         << i << endl;

                    sendPacket(sock, receiver, frame);
                }
            }
        }

        // Slide the window past consecutive ACKed frames
        while (base < totalFrames && acknowledged[base]) {
            base++;
        }

        cout << "Current window base: " << base << endl;
    }

    cout << "\nAll frames acknowledged!\n";

    // Send END frame and wait for final ACK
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

    cout << "Selective Repeat Receiver waiting for sender...\n";

    int base = 0;

    bool dropFirstFrame1 = true;

    vector<char> data;
    vector<bool> received;

    char buffer[1024];

    while (true) {

        sockaddr_in client{};
        int clientLength = sizeof(client);

        int n = recvfrom(sock, buffer, sizeof(buffer) - 1,
                         0, (sockaddr*)&client, &clientLength);

        if (n <= 0)
            continue;

        buffer[n] = '\0';

        string packet(buffer);

        // Handle END frame
        if (packet.rfind("END|", 0) == 0) {

            int total;

            try {
                total = stoi(packet.substr(4));
            }
            catch (...) {
                cout << "Invalid END frame.\n";
                continue;
            }

            if (total == base) {

                cout << "\nAll frames received in order.\n";

                sendPacket(sock, client,
                           "ACK|" + to_string(total));

                cout << "Final ACK sent.\n";
                break;
            }

            cout << "Missing frames. Waiting for retransmission.\n";

            sendPacket(sock, client,
                       "ACK|" + to_string(base - 1));

            continue;
        }

        // Check frame format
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

        // Simulate loss of Frame 1 only once
        if (seq == 1 && dropFirstFrame1) {

            cout << "\nFrame 1 intentionally dropped!\n";

            dropFirstFrame1 = false;
            continue;
        }

        // Frame is within the receiving window
        if (seq >= base && seq < base + WINDOW_SIZE) {

            if (seq >= (int)data.size()) {
                data.resize(seq + 1);
                received.resize(seq + 1, false);
            }

            if (!received[seq]) {

                data[seq] = (char)ascii;
                received[seq] = true;

                cout << "\nFrame " << seq
                     << " received and buffered.\n";
            }
            else {
                cout << "\nDuplicate Frame " << seq
                     << " received.\n";
            }

            // Send individual ACK
            sendPacket(sock, client,
                       "ACK|" + to_string(seq));

            cout << "Individual ACK " << seq
                 << " sent.\n";

            // Deliver consecutive frames in order
            while (base < (int)received.size() &&
                   received[base]) {

                cout << "Delivering Frame "
                     << base << " to upper layer.\n";

                base++;
            }

        }
        else if (seq < base) {

            cout << "\nDuplicate old Frame "
                 << seq << " received.\n";

            sendPacket(sock, client,
                       "ACK|" + to_string(seq));

            cout << "ACK " << seq << " resent.\n";

        }
        else {

            cout << "\nFrame outside receiving window. Discarded.\n";
        }
    }

    cout << "\nFinal received message: ";

    for (char ch : data) {
        cout << ch;
    }

    cout << endl;

    closesocket(sock);
    WSACleanup();
}

int main() {
    int choice;

    cout << "===== SELECTIVE REPEAT ARQ =====\n";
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
