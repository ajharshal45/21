
/*
================================================================================
ASSIGNMENT 13: UDP File Transfer (Script, Text, Audio, Video) - SENDER (Client)

HOW TO COMPILE & RUN:
  Compile : g++ UDP_File_Sender.cpp -o UDP_File_Sender.exe -lws2_32
  Run     : Start UDP_File_Receiver.exe FIRST in Terminal 1, then in Terminal 2:
            .\UDP_File_Sender.exe
  Input   : File path (e.g., script.py, notes.txt, song.mp3, or clip.mp4)
            (Run once per file type to transfer all 4 types.)
  Wireshark Filter: udp.port == 5002

PSEUDOCODE:
  1. Initialize Winsock and read source filename `inName`.
  2. Open file in binary mode (`ios::binary`).
  3. Create UDP socket and configure receiver address 127.0.0.1:5002.
  4. Loop reading 1024-byte chunks: sendto() each chunk and Sleep(1) to prevent overflow.
  5. Send 3-byte `"EOF"` marker packet so receiver knows transfer finished.
  6. Close file & socket and clean up Winsock.
================================================================================
*/

#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

const char* SERVER_IP = "127.0.0.1";
const int PORT = 5002;

int main() {
    // [BLOCK 1] Initialize Winsock and open source file in binary mode
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    cout << "\n========== UDP FILE SENDER ==========\n";
    string inName;
    cout << "Enter file to send (script/text/audio/video): ";
    getline(cin, inName);

    if (inName.size() >= 2 && inName.front() == '"' && inName.back() == '"')
        inName = inName.substr(1, inName.size() - 2);

    ifstream in(inName.c_str(), ios::binary);
    if (!in) {
        cout << "Cannot open file!\n";
        WSACleanup();
        return 1;
    }

    // [BLOCK 2] Create UDP socket and configure receiver address (127.0.0.1:5002)
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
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

    // [BLOCK 3] Send file in 1024-byte UDP datagrams with 1 ms pacing, then send "EOF"
    char buf[1024];
    long long total = 0;
    while (in.read(buf, sizeof(buf)) || in.gcount() > 0) {
        int bytes = (int)in.gcount();
        sendto(sock, buf, bytes, 0, (sockaddr*)&srv, sizeof(srv));
        total += bytes;
        Sleep(1); // Small delay prevents UDP buffer overflow on larger files
    }

    sendto(sock, "EOF", 3, 0, (sockaddr*)&srv, sizeof(srv));
    cout << "Sent " << total << " bytes via UDP.\n";

    // [BLOCK 4] Close file & socket and clean up Winsock
    in.close();
    closesocket(sock);
    WSACleanup();
    return 0;
}
