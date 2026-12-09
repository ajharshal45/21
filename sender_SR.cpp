
/*
================================================================================
EXPERIMENT 7: Selective Repeat Sliding Window Protocol - SENDER (Peer 1)

HOW TO COMPILE & RUN:
  Compile : g++ sender_SR.cpp -o sender_SR.exe -lws2_32
  Run     : Start receiver_SR.exe FIRST in Terminal 1, then in Terminal 2:
            .\sender_SR.exe
  Input   : Total frames (e.g., 6) and Window size (e.g., 3)
  Wireshark Filter: udp.port == 9007

PSEUDOCODE:
  1. Read `totalFrames` and `winSize`, create boolean array `acked[1..totalFrames]`.
  2. Create UDP socket with 800 ms receive timeout (`SO_RCVTIMEO`).
  3. Set `base = 1`.
  4. While base <= totalFrames:
       - For f in [base .. min(base+winSize-1, totalFrames)]:
           if NOT acked[f], send `"FRAME <f>"`.
       - Read replies: if `"ACK <f>"`, mark acked[f] = true; if `"NACK <f>"`, leave unacked.
       - Advance `base` past all consecutively acknowledged frames.
  5. Send `"DONE"` and clean up.
================================================================================
*/

#include <iostream>
#include <vector>
#include <string>
#include <cstdio>
#include <algorithm>
#include <winsock2.h>
using namespace std;

const char* SERVER_IP = "127.0.0.1";
const int PORT = 9007;

int main() {
    // [BLOCK 1] Initialize Winsock and read total frames + window size
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    int totalFrames = 0, winSize = 0;
    cout << "\n========== SELECTIVE REPEAT SENDER ==========\n";
    cout << "Enter total frames: ";
    cin >> totalFrames;
    cout << "Enter window size: ";
    cin >> winSize;

    if (totalFrames <= 0 || winSize <= 0) {
        cout << "Total frames and window size must be positive!\n";
        WSACleanup();
        return 1;
    }

    // [BLOCK 2] Create UDP socket, set 800 ms timeout, and set receiver address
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

    // [BLOCK 3] Selective Repeat loop: send only unACKed frames, handle ACK/NACK, slide base
    vector<bool> acked(totalFrames + 1, false);
    int base = 1;
    char buf[128];

    while (base <= totalFrames) {
        int end = min(base + winSize - 1, totalFrames);
        cout << "\nWindow [" << base << " .. " << end << "]\n";

        int sentCount = 0;
        for (int f = base; f <= end; f++) {
            if (acked[f]) continue;
            string pkt = "FRAME " + to_string(f);
            cout << "  Sending " << pkt << "\n";
            sendto(sock, pkt.c_str(), (int)pkt.size(), 0, (sockaddr*)&srv, sizeof(srv));
            sentCount++;
        }

        for (int i = 0; i < sentCount; i++) {
            sockaddr_in from{};
            int len = sizeof(from);
            int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &len);
            if (n <= 0) break;

            buf[n] = '\0';
            int f = 0;
            if (sscanf(buf, "ACK %d", &f) == 1 && f >= 1 && f <= totalFrames) {
                acked[f] = true;
                cout << "  Received " << buf << "\n";
            } else {
                cout << "  Received " << buf << " (will retransmit)\n";
            }
        }

        while (base <= totalFrames && acked[base]) base++;
    }

    // [BLOCK 4] Send DONE signal and clean up
    sendto(sock, "DONE", 4, 0, (sockaddr*)&srv, sizeof(srv));
    cout << "All frames sent using Selective Repeat!\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
