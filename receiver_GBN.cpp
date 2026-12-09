
/*
================================================================================
EXPERIMENT 6: Go-Back-N Sliding Window Protocol - RECEIVER (Peer 2)

HOW TO COMPILE & RUN:
  Compile : g++ receiver_GBN.cpp -o receiver_GBN.exe -lws2_32
  Run     : Run THIS program FIRST in Terminal 1:
            .\receiver_GBN.exe
            Then run sender_GBN.exe in Terminal 2.
  Wireshark Filter: udp.port == 9006

PSEUDOCODE:
  1. Start Winsock, create UDP socket, and bind() to port 9006.
  2. Set `expected = 1`.
  3. Loop receiving frames via recvfrom():
       - If `"DONE"` -> break.
       - Simulate 20% packet loss (`rand() % 5 == 0`) by dropping without ACK.
       - If frame == expected -> accept, send `"ACK <f>"`, and expected++.
       - Else (out-of-order) -> discard frame and re-send `"ACK <expected-1>"`.
  4. Close socket and clean up.
================================================================================
*/

#include <iostream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <winsock2.h>
using namespace std;

const int PORT = 9006;

int main() {
    // [BLOCK 1] Initialize Winsock, create UDP socket, and bind to port 9006
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    srand((unsigned)time(NULL));

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Bind failed! Port may already be in use.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "\n========== GO-BACK-N RECEIVER ==========\n";
    cout << "Listening on UDP port " << PORT << "...\n";

    // [BLOCK 2] Receive frames, simulate 20% drop, enforce in-order delivery, send ACKs
    int expected = 1;
    char buf[128];

    while (true) {
        sockaddr_in cli{};
        int len = sizeof(cli);
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&cli, &len);
        if (n <= 0) break;

        buf[n] = '\0';
        if (string(buf) == "DONE") {
            cout << "Transmission complete.\n";
            break;
        }

        int f = 0;
        if (sscanf(buf, "FRAME %d", &f) != 1) continue;

        if (rand() % 5 == 0) { // Simulate 20% packet loss
            cout << "Simulated drop of Frame " << f << "\n";
            continue;
        }

        if (f == expected) {
            cout << "Accepted Frame " << f << " -> sending ACK " << f << "\n";
            string ack = "ACK " + to_string(f);
            sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&cli, len);
            expected++;
        } else {
            cout << "Out-of-order Frame " << f << " (expected " << expected
                 << ") -> discarded, ACK " << (expected - 1) << "\n";
            string ack = "ACK " + to_string(expected - 1);
            sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&cli, len);
        }
    }

    // [BLOCK 3] Clean up socket and Winsock
    closesocket(sock);
    WSACleanup();
    return 0;
}
