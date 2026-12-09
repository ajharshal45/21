
/*
================================================================================
ASSIGNMENT 13: UDP File Transfer (Script, Text, Audio, Video) - RECEIVER (Server)

HOW TO COMPILE & RUN:
  Compile : g++ UDP_File_Receiver.cpp -o UDP_File_Receiver.exe -lws2_32
  Run     : Run THIS program FIRST in Terminal 1:
            .\UDP_File_Receiver.exe
            Enter output filename (e.g., recv.py, recv.txt, recv.mp3, recv.mp4).
            Then run UDP_File_Sender.exe in Terminal 2.
  Wireshark Filter: udp.port == 5002

PSEUDOCODE:
  1. Initialize Winsock and read output filename `outName`.
  2. Create UDP socket and bind() to port 5002.
  3. Open output file in binary mode (`ios::binary`).
  4. Loop receiving packets via recvfrom():
       - If packet is exact 3-byte `"EOF"` -> break.
       - Otherwise write `n` bytes to output file.
  5. Close file & socket and clean up Winsock.
================================================================================
*/

#include <iostream>
#include <fstream>
#include <cstring>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5002;

int main() {
    // [BLOCK 1] Initialize Winsock and read output filename
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    cout << "\n========== UDP FILE RECEIVER ==========\n";
    string outName;
    cout << "Enter output filename (e.g., recv.txt / recv.py / recv.mp3 / recv.mp4): ";
    getline(cin, outName);

    if (outName.size() >= 2 && outName.front() == '"' && outName.back() == '"')
        outName = outName.substr(1, outName.size() - 2);

    // [BLOCK 2] Create UDP socket and bind to port 5002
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

    cout << "UDP File Server listening on port " << PORT << "...\n";

    // [BLOCK 3] Open binary output file and write incoming datagrams until "EOF"
    ofstream out(outName.c_str(), ios::binary);
    if (!out) {
        cout << "Cannot create output file!\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    char buf[1024];
    long long total = 0;

    while (true) {
        sockaddr_in cli{};
        int len = sizeof(cli);
        int n = recvfrom(sock, buf, sizeof(buf), 0, (sockaddr*)&cli, &len);
        if (n <= 0) break;
        if (n == 3 && memcmp(buf, "EOF", 3) == 0) break;

        out.write(buf, n);
        total += n;
    }

    cout << "Received " << total << " bytes -> saved to " << outName << "\n";
    // [BLOCK 4] Close file & socket and clean up Winsock
    out.close();
    closesocket(sock);
    WSACleanup();
    return 0;
}
