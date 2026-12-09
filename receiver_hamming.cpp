
/*
================================================================================
EXPERIMENT 3: Hamming Code (12,8) Error Detection & Correction - RECEIVER (Peer 2)

HOW TO COMPILE & RUN:
  Compile : g++ receiver_hamming.cpp -o receiver_hamming.exe -lws2_32
  Run     : Run THIS program FIRST in Terminal 1:
            .\receiver_hamming.exe
            Then run sender_hamming.exe in Terminal 2.
  Wireshark Filter: udp.port == 9003

PSEUDOCODE:
  1. Start Winsock, create UDP socket, and bind() to port 9003.
  2. Wait via recvfrom() for a 12-bit Hamming codeword from sender.
  3. Compute syndrome by checking even parity at positions p = 1, 2, 4, 8.
  4. If syndrome == 0 -> no error; else flip h[syndrome] to correct the 1-bit error.
  5. Extract 8 data bits from positions {3, 5, 6, 7, 9, 10, 11, 12} to recover char.
  6. Send ACK reply back to sender via sendto() and clean up.
================================================================================
*/

#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 9003;

int main() {
    // [BLOCK 1] Initialize Winsock, create UDP socket, and bind to port 9003
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{}, cli{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Bind failed! Port may already be in use.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "\n========== HAMMING (12,8) RECEIVER ==========\n";
    cout << "Listening on UDP port " << PORT << "...\n";

    // [BLOCK 2] Receive 12-bit codeword from sender
    char buf[64] = {0};
    int len = sizeof(cli);
    int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&cli, &len);
    if (n >= 12) {
        int h[13] = {0};
        for (int i = 1; i <= 12; i++) h[i] = buf[i - 1] - '0';
        cout << "Received 12-bit code: " << string(buf, 12) << "\n";

        // [BLOCK 3] Compute syndrome across parity bits (1, 2, 4, 8)
        int syndrome = 0;
        for (int p = 1; p <= 8; p *= 2) {
            int parity = 0;
            for (int i = 1; i <= 12; i++)
                if (i & p) parity ^= h[i];
            if (parity != 0) syndrome += p;
        }

        // [BLOCK 4] Correct single-bit error if found, decode char, and send ACK
        string reply;
        if (syndrome == 0) {
            cout << "No error detected.\n";
            reply = "ACK: No error";
        } else if (syndrome >= 1 && syndrome <= 12) {
            cout << "Error detected at bit position: " << syndrome << " -> correcting.\n";
            h[syndrome] ^= 1;
            reply = "ACK: Corrected bit " + to_string(syndrome);
        } else {
            cout << "Uncorrectable error (syndrome=" << syndrome << ").\n";
            reply = "NACK: Uncorrectable error";
        }

        int dataPos[8] = {3, 5, 6, 7, 9, 10, 11, 12};
        int decoded = 0;
        for (int i = 0; i < 8; i++) decoded = (decoded << 1) | h[dataPos[i]];
        cout << "Decoded ASCII character: " << (char)decoded << "\n";

        sendto(sock, reply.c_str(), (int)reply.size(), 0, (sockaddr*)&cli, len);
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
