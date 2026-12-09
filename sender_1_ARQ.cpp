
/*
================================================================================
EXPERIMENT 5: One-Bit Sliding Window ARQ (Stop-and-Wait) - SENDER (Peer 1)

HOW TO COMPILE & RUN:
  Compile : g++ sender_1_ARQ.cpp -o sender_1_ARQ.exe -lws2_32
  Run     : Start receiver_1_ARQ.exe FIRST in Terminal 1, then in Terminal 2:
            .\sender_1_ARQ.exe
  Input   : Number of frames to send (e.g., 5)
  Wireshark Filter: udp.port == 9005

PSEUDOCODE:
  1. Read `totalFrames` and create UDP socket with a 1000 ms receive timeout.
  2. Set `seq = 0`, `frame = 1`.
  3. While frame <= totalFrames:
       - Send `"FRAME <frame> SEQ <seq>"` to 127.0.0.1:9005.
       - Wait for `"ACK <expectedSeq>"` using recvfrom().
       - If ACK matches (1 - seq): flip seq = 1 - seq and move to frame + 1.
       - If timeout: print timeout and retransmit the same frame.
  4. Send `"DONE"` and close socket.
================================================================================
*/

#include <iostream>
#include <string>
#include <cstdio>
#include <winsock2.h>
using namespace std;

const char* SERVER_IP = "127.0.0.1";
const int PORT = 9005;

int main() {
    // [BLOCK 1] Initialize Winsock and read total frames to transmit
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    int totalFrames = 0;
    cout << "\n========== ONE-BIT ARQ SENDER ==========\n";
    cout << "Enter number of frames to send: ";
    cin >> totalFrames;

    if (totalFrames <= 0) {
        cout << "Number of frames must be positive!\n";
        WSACleanup();
        return 1;
    }

    // [BLOCK 2] Create UDP socket, set 1-second receive timeout, and set server address
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    DWORD timeout = 1000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr(SERVER_IP);
    srv.sin_port = htons(PORT);

    // [BLOCK 3] Stop-and-Wait ARQ loop with alternating 0/1 sequence numbers
    int seq = 0, frame = 1;
    char buf[128];

    while (frame <= totalFrames) {
        string pkt = "FRAME " + to_string(frame) + " SEQ " + to_string(seq);
        cout << "Sending: " << pkt << "\n";
        sendto(sock, pkt.c_str(), (int)pkt.size(), 0, (sockaddr*)&srv, sizeof(srv));

        sockaddr_in from{};
        int len = sizeof(from);
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &len);
        if (n > 0) {
            buf[n] = '\0';
            int ackSeq = -1;
            if (sscanf(buf, "ACK %d", &ackSeq) == 1 && ackSeq == 1 - seq) {
                cout << "Received: " << buf << "\n";
                seq = 1 - seq;
                frame++;
            }
        } else {
            cout << "Timeout! Retransmitting Frame " << frame << "...\n";
        }
    }

    // [BLOCK 4] Notify receiver completion and clean up
    sendto(sock, "DONE", 4, 0, (sockaddr*)&srv, sizeof(srv));
    cout << "All frames sent!\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
