
/*
================================================================================
ASSIGNMENT 12 (a & b): TCP Audio & Video File Transfer - SENDER (Client)

HOW TO COMPILE & RUN:
  Compile : g++ TCP_Media_Sender.cpp -o TCP_Media_Sender.exe -lws2_32
  Run     : Start TCP_Media_Receiver.exe FIRST in Terminal 1, then in Terminal 2:
            .\TCP_Media_Sender.exe
  Input   : Path to audio or video file (e.g., song.mp3 or clip.mp4)
  Wireshark Filter: tcp.port == 5001

PSEUDOCODE:
  1. Initialize Winsock and read media file path `inName` (strip quotes if any).
  2. Open input file in binary mode (`ios::binary`).
  3. Create TCP socket and connect() to 127.0.0.1:5001.
  4. Loop reading 4096-byte chunks from file and calling send() until all bytes sent.
  5. Close file and socket (sends TCP FIN so receiver knows file ended) and clean up.
================================================================================
*/

#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

const char* SERVER_IP = "127.0.0.1";
const int PORT = 5001;

int main() {
    // [BLOCK 1] Initialize Winsock and open source audio/video file in binary mode
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    cout << "\n========== TCP MEDIA SENDER ==========\n";
    string inName;
    cout << "Enter audio/video file to send (e.g., song.mp3 or clip.mp4): ";
    getline(cin, inName);

    if (inName.size() >= 2 && inName.front() == '"' && inName.back() == '"')
        inName = inName.substr(1, inName.size() - 2);

    ifstream in(inName.c_str(), ios::binary);
    if (!in) {
        cout << "Cannot open file!\n";
        WSACleanup();
        return 1;
    }

    // [BLOCK 2] Create TCP socket and connect to receiver at 127.0.0.1:5001
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        in.close();
        WSACleanup();
        return 1;
    }

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr(SERVER_IP);
    srv.sin_port = htons(PORT);

    if (connect(sock, (sockaddr*)&srv, sizeof(srv)) == SOCKET_ERROR) {
        cout << "Connection failed! Start receiver first.\n";
        in.close();
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // [BLOCK 3] Stream file in 4096-byte binary chunks (inner loop handles partial sends)
    char buf[4096];
    long long total = 0;
    while (in.read(buf, sizeof(buf)) || in.gcount() > 0) {
        int bytes = (int)in.gcount();
        int sent = 0;
        while (sent < bytes) {
            int n = send(sock, buf + sent, bytes - sent, 0);
            if (n <= 0) break;
            sent += n;
        }
        if (sent < bytes) break;
        total += sent;
    }
    cout << "Sent " << total << " bytes.\n";

    // [BLOCK 4] Close file & socket (sends TCP FIN) and clean up Winsock
    in.close();
    closesocket(sock);
    WSACleanup();
    return 0;
}
