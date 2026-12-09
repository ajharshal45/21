
/*
================================================================================
EXPERIMENT 6: Go-Back-N Sliding Window Protocol - SENDER (Peer 1)

HOW TO COMPILE & RUN:
  Compile : g++ sender_GBN.cpp -o sender_GBN.exe -lws2_32
  Run     : Start receiver_GBN.exe FIRST in Terminal 1, then in Terminal 2:
            .\sender_GBN.exe
  Input   : Total frames (e.g., 6) and Window size (e.g., 3)
  Wireshark Filter: udp.port == 9006

PSEUDOCODE:
  1. Read `totalFrames` and `winSize`.
  2. Create UDP socket with 800 ms receive timeout (`SO_RCVTIMEO`).
  3. Set `base = 1`.
  4. While base <= totalFrames:
       - Send all frames in current window [base .. min(base+winSize-1, totalFrames)].
       - Receive cumulative ACKs and track highest `ackUpTo`.
       - If ackUpTo < end -> timeout/loss occurred; go back to ackUpTo + 1.
       - Slide window: `base = ackUpTo + 1`.
  5. Send `"DONE"` and close socket.
================================================================================
*/

#include <iostream>
#include <string>
#include <cstdio>
#include <algorithm>
#include <winsock2.h>
using namespace std;

const char* SERVER_IP = "127.0.0.1";
const int PORT = 9006;

int main() {
    // [BLOCK 1] Initialize Winsock and read total frames + window size
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    int totalFrames = 0, winSize = 0;
    cout << "\n========== GO-BACK-N SENDER ==========\n";
    cout << "Enter total frames: ";
    cin >> totalFrames;
    cout << "Enter window size: ";
    cin >> winSize;

    if (totalFrames <= 0 || winSize <= 0) {
        cout << "Total frames and window size must be positive!\n";
        WSACleanup();
        return 1;
    }

    // [BLOCK 2] Create UDP socket, set 800 ms timeout, and configure server address
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    DWORD timeout = 800;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr(SERVER_IP);
    srv.sin_port = htons(PORT);

    // [BLOCK 3] Sliding window loop: send full window, collect ACKs, slide or go back
    int base = 1;
    char buf[128];

    while (base <= totalFrames) {
        int end = min(base + winSize - 1, totalFrames);
        cout << "\nSending window [" << base << " .. " << end << "]\n";
        for (int f = base; f <= end; f++) {
            string pkt = "FRAME " + to_string(f);
            sendto(sock, pkt.c_str(), (int)pkt.size(), 0, (sockaddr*)&srv, sizeof(srv));
        }

        int ackUpTo = base - 1;
        for (int i = base; i <= end; i++) {
            sockaddr_in from{};
            int len = sizeof(from);
            int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &len);
            if (n <= 0) break;

            buf[n] = '\0';
            int a = 0;
            if (sscanf(buf, "ACK %d", &a) == 1 && a > ackUpTo) {
                ackUpTo = a;
            }
            cout << "  Received " << buf << "\n";
        }

        if (ackUpTo < end)
            cout << "Timeout/Loss! Going back to Frame " << (ackUpTo + 1) << "\n";
        base = ackUpTo + 1;
    }

    // [BLOCK 4] Send DONE signal and clean up
    sendto(sock, "DONE", 4, 0, (sockaddr*)&srv, sizeof(srv));
    cout << "All frames sent using Go-Back-N!\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
