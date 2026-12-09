
/*
================================================================================
EXPERIMENT 5: One-Bit Sliding Window ARQ (Stop-and-Wait) - RECEIVER (Peer 2)

HOW TO COMPILE & RUN:
  Compile : g++ receiver_1_ARQ.cpp -o receiver_1_ARQ.exe -lws2_32
  Run     : Run THIS program FIRST in Terminal 1:
            .\receiver_1_ARQ.exe
            Then run sender_1_ARQ.exe in Terminal 2.
  Wireshark Filter: udp.port == 9005

PSEUDOCODE:
  1. Start Winsock, create UDP socket, and bind() to port 9005.
  2. Set `expectedSeq = 0`.
  3. Loop receiving packets via recvfrom():
       - If `"DONE"` -> break.
       - Simulate 25% packet/ACK drop (`rand() % 4 == 0`) by skipping reply.
       - If seq == expectedSeq -> accept frame and flip expectedSeq = 1 - expectedSeq.
       - Else -> duplicate frame (discard data).
       - Send `"ACK <expectedSeq>"` back to sender.
  4. Close socket and exit.
================================================================================
*/

#include <iostream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <winsock2.h>
using namespace std;

const int PORT = 9005;

int main() {
    // [BLOCK 1] Initialize Winsock, create UDP socket, and bind to port 9005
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

    cout << "\n========== ONE-BIT ARQ RECEIVER ==========\n";
    cout << "Listening on UDP port " << PORT << "...\n";

    // [BLOCK 2] Receive frames, simulate 25% loss, check sequence, and send ACK
    int expectedSeq = 0;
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

        int frameNo = 0, seq = -1;
        if (sscanf(buf, "FRAME %d SEQ %d", &frameNo, &seq) != 2) continue;

        if (rand() % 4 == 0) { // Simulate 25% ACK/Frame loss
            cout << "Simulated drop of Frame " << frameNo << " (Seq=" << seq << ")\n";
            continue;
        }

        if (seq == expectedSeq) {
            cout << "Accepted Frame " << frameNo << " (Seq=" << seq << ")\n";
            expectedSeq = 1 - expectedSeq;
        } else {
            cout << "Duplicate Frame " << frameNo << " (Seq=" << seq << "), re-sending ACK\n";
        }

        string ack = "ACK " + to_string(expectedSeq);
        sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&cli, len);
    }

    // [BLOCK 3] Clean up socket and Winsock
    closesocket(sock);
    WSACleanup();
    return 0;
}
