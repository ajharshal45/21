
/*
================================================================================
ASSIGNMENT 12 (a & b): TCP Audio & Video File Transfer - RECEIVER (Server)

HOW TO COMPILE & RUN:
  Compile : g++ TCP_Media_Receiver.cpp -o TCP_Media_Receiver.exe -lws2_32
  Run     : Run THIS program FIRST in Terminal 1:
            .\TCP_Media_Receiver.exe
            Enter output name (e.g., recv_audio.mp3 or recv_video.mp4).
            Then run TCP_Media_Sender.exe in Terminal 2.
  Wireshark Filter: tcp.port == 5001

PSEUDOCODE:
  1. Initialize Winsock and read output filename `outName`.
  2. Create TCP socket, bind() to port 5001, listen(), and accept() sender -> `cli`.
  3. Open output file in binary mode (`ios::binary`).
  4. Loop calling recv() in 4096-byte chunks and writing to file until recv() <= 0 (TCP FIN).
  5. Close output file, sockets, and clean up Winsock.
================================================================================
*/

#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5001;

int main() {
    // [BLOCK 1] Initialize Winsock and read destination audio/video filename
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    cout << "\n========== TCP MEDIA RECEIVER ==========\n";
    string outName;
    cout << "Enter output filename (e.g., recv_audio.mp3 or recv_video.mp4): ";
    getline(cin, outName);

    if (outName.size() >= 2 && outName.front() == '"' && outName.back() == '"')
        outName = outName.substr(1, outName.size() - 2);

    // [BLOCK 2] Create TCP socket, bind port 5001, listen, and accept sender
    SOCKET srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(srv, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Bind failed! Port may already be in use.\n";
        closesocket(srv);
        WSACleanup();
        return 1;
    }

    if (listen(srv, 1) == SOCKET_ERROR) {
        cout << "Listen failed!\n";
        closesocket(srv);
        WSACleanup();
        return 1;
    }

    cout << "TCP Media Server listening on port " << PORT << "...\n";

    SOCKET cli = accept(srv, NULL, NULL);
    if (cli == INVALID_SOCKET) {
        cout << "Accept failed!\n";
        closesocket(srv);
        WSACleanup();
        return 1;
    }

    // [BLOCK 3] Open output file in binary mode and write received TCP chunks until FIN
    ofstream out(outName.c_str(), ios::binary);
    if (!out) {
        cout << "Cannot create output file!\n";
        closesocket(cli);
        closesocket(srv);
        WSACleanup();
        return 1;
    }

    char buf[4096];
    int n;
    long long total = 0;
    while ((n = recv(cli, buf, sizeof(buf), 0)) > 0) {
        out.write(buf, n);
        total += n;
    }
    cout << "Received " << total << " bytes -> saved to " << outName << "\n";

    // [BLOCK 4] Close file & sockets and clean up Winsock
    out.close();
    closesocket(cli);
    closesocket(srv);
    WSACleanup();
    return 0;
}
