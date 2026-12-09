
/*
================================================================================
EXPERIMENT 3: Hamming Code (12,8) Error Detection & Correction - SENDER (Peer 1)

HOW TO COMPILE & RUN:
  Compile : g++ sender_hamming.cpp -o sender_hamming.exe -lws2_32
  Run     : Start receiver_hamming.exe FIRST in Terminal 1, then in Terminal 2:
            .\sender_hamming.exe
  Input   : Enter 1 ASCII character (e.g., A) and bit position to flip (0-12)
  Wireshark Filter: udp.port == 9003

PSEUDOCODE:
  1. Start Winsock and read an ASCII character `ch`.
  2. Place its 8 bits into data positions {3, 5, 6, 7, 9, 10, 11, 12} of h[1..12].
  3. Compute even parity bits at powers-of-two positions {1, 2, 4, 8}.
  4. Ask user for a bit position (1..12) to flip (or 0 for no error).
  5. Create UDP socket and sendto() the 12-bit codeword to 127.0.0.1:9003.
  6. Wait with recvfrom() for receiver's ACK/correction reply and print it.
================================================================================
*/

#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const char* SERVER_IP = "127.0.0.1";
const int PORT = 9003;

int main() {
    // [BLOCK 1] Initialize Windows Sockets (Winsock 2.2)
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    // [BLOCK 2] Read input character and encode 8 data bits + 4 parity bits into h[1..12]
    char ch;
    cout << "\n========== HAMMING (12,8) SENDER ==========\n";
    cout << "Enter an ASCII character to send: ";
    cin >> ch;

    int ascii = (unsigned char)ch;
    int h[13] = {0};
    int dataPos[8] = {3, 5, 6, 7, 9, 10, 11, 12};
    for (int i = 0; i < 8; i++)
        h[dataPos[i]] = (ascii >> (7 - i)) & 1;

    for (int p = 1; p <= 8; p *= 2) {
        int parity = 0;
        for (int i = 1; i <= 12; i++)
            if (i & p) parity ^= h[i];
        h[p] = parity;
    }

    // [BLOCK 3] Optionally flip 1 bit to simulate transmission error
    int errPos = 0;
    cout << "Enter bit position to flip (1-12, or 0 for no error): ";
    cin >> errPos;
    if (errPos >= 1 && errPos <= 12) h[errPos] ^= 1;

    string code;
    for (int i = 1; i <= 12; i++) code += char('0' + h[i]);
    cout << "Sending 12-bit Hamming code: " << code << "\n";

    // [BLOCK 4] Create UDP socket, send 12-bit codeword, and receive ACK
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr(SERVER_IP);
    srv.sin_port = htons(PORT);

    sendto(sock, code.c_str(), (int)code.size(), 0, (sockaddr*)&srv, sizeof(srv));

    char buf[128] = {0};
    sockaddr_in from{};
    int len = sizeof(from);
    int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &len);
    if (n > 0) cout << "Receiver replied: " << buf << "\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
