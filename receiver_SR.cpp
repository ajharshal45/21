
/*
================================================================================
EXPERIMENT 7: Selective Repeat Sliding Window Protocol - RECEIVER (Peer 2)

HOW TO COMPILE & RUN:
  Compile : g++ receiver_SR.cpp -o receiver_SR.exe -lws2_32
  Run     : Run THIS program FIRST in Terminal 1:
            .\receiver_SR.exe
            Then run sender_SR.exe in Terminal 2.
  Wireshark Filter: udp.port == 9007

PSEUDOCODE:
  1. Start Winsock, create UDP socket, and bind() to port 9007.
  2. Loop receiving packets via recvfrom():
       - If `"DONE"` -> break.
       - Simulate 25% corruption/loss (`rand() % 4 == 0`) -> send `"NACK <f>"`.
       - Otherwise accept/buffer frame f -> send `"ACK <f>"`.
  3. Close socket and clean up.
================================================================================
*/

#include <iostream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <winsock2.h>
using namespace std;

const int PORT = 9007;

int main() {
    // [BLOCK 1] Initialize Winsock, create UDP socket, and bind to port 9007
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

    cout << "\n========== SELECTIVE REPEAT RECEIVER ==========\n";
    cout << "Listening on UDP port " << PORT << "...\n";

    // [BLOCK 2] Receive frames, simulate 25% loss with NACK, or accept with ACK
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

        if (rand() % 4 == 0) { // Simulate 25% loss -> send NACK
            cout << "Frame " << f << " corrupted/lost -> sending NACK " << f << "\n";
            string nack = "NACK " + to_string(f);
            sendto(sock, nack.c_str(), (int)nack.size(), 0, (sockaddr*)&cli, len);
        } else {
            cout << "Buffered/Accepted Frame " << f << " -> sending ACK " << f << "\n";
            string ack = "ACK " + to_string(f);
            sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&cli, len);
        }
    }

    // [BLOCK 3] Clean up socket and Winsock
    closesocket(sock);
    WSACleanup();
    return 0;
}
