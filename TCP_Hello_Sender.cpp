
/*
================================================================================
EXPERIMENT 10 (a & b): TCP Say Hello & File Transfer - CLIENT / SENDER

HOW TO COMPILE & RUN:
  Compile : g++ TCP_Hello_Sender.cpp -o TCP_Hello_Sender.exe -lws2_32
  Run     : Start TCP_Hello_Receiver.exe FIRST in Terminal 1, then in Terminal 2:
            .\TCP_Hello_Sender.exe
  Menu    : Choose 1 (Say Hello) or 2 (File Transfer, e.g., sample.txt)
  Wireshark Filter: tcp.port == 5000

PSEUDOCODE:
  1. Initialize Winsock, create TCP socket, and connect() to 127.0.0.1:5000.
  2. Display menu: (1) Say Hello, (2) File Transfer.
  3. If choice == 1: send "1", send greeting, recv() reply, print it.
  4. If choice == 2: open file in binary mode, send "2", loop reading 4096-byte
     chunks and send() them until EOF.
  5. Close socket (sends TCP FIN) and clean up Winsock.
================================================================================
*/

#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <winsock2.h>
using namespace std;

const char* SERVER_IP = "127.0.0.1";
const int PORT = 5000;

int main() {
    // [BLOCK 1] Initialize Winsock, create TCP socket, and connect to server port 5000
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr(SERVER_IP);
    srv.sin_port = htons(PORT);

    if (connect(sock, (sockaddr*)&srv, sizeof(srv)) == SOCKET_ERROR) {
        cout << "Connection failed! Start receiver first.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // [BLOCK 2] Display menu and get user choice
    cout << "\n========== TCP SENDER ==========\n";
    cout << "1. Say Hello\n";
    cout << "2. File Transfer\n";
    cout << "Enter choice: ";
    string choice;
    getline(cin, choice);

    // [BLOCK 3] Option 1: Say Hello exchange | Option 2: Binary file transfer
    if (choice == "1") {
        send(sock, "1", 1, 0);

        const char* msg = "Hello from Client!";
        send(sock, msg, (int)strlen(msg), 0);

        char buf[1024] = {0};
        int n = recv(sock, buf, sizeof(buf) - 1, 0);
        if (n > 0) cout << "Server says: " << buf << "\n";
    }
    else if (choice == "2") {
        string filename;
        cout << "Enter file name (press Enter for sample.txt): ";
        getline(cin, filename);
        if (filename.empty()) filename = "sample.txt";

        ifstream in(filename.c_str(), ios::binary);
        if (!in) {
            cout << "Cannot open file!\n";
            closesocket(sock);
            WSACleanup();
            return 1;
        }

        send(sock, "2", 1, 0);

        char buf[4096];
        while (in.read(buf, sizeof(buf)) || in.gcount() > 0) {
            send(sock, buf, (int)in.gcount(), 0);
        }
        cout << "File sent successfully.\n";
        in.close();
    }
    else {
        cout << "Invalid choice!\n";
    }

    // [BLOCK 4] Close socket (triggers TCP FIN) and clean up Winsock
    closesocket(sock);
    WSACleanup();
    return 0;
}
