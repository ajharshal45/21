
/*
================================================================================
ASSIGNMENT 11 (a & b): TCP Arithmetic & Trigonometry Calculator - CLIENT

HOW TO COMPILE & RUN:
  Compile : g++ TCP_Calculator_Client.cpp -o TCP_Calculator_Client.exe -lws2_32
  Run     : Start TCP_Calculator_Server.exe FIRST in Terminal 1, then in Terminal 2:
            .\TCP_Calculator_Client.exe
  Menu    : 1. Arithmetic (e.g., 10 + 5) | 2. Trigonometry (e.g., sin 30) | 3. Exit
  Wireshark Filter: tcp.port == 5000

PSEUDOCODE:
  1. Initialize Winsock, create TCP socket, and connect() to 127.0.0.1:5000.
  2. Loop displaying menu: (1) Arithmetic, (2) Trigonometry, (3) Exit.
  3. If choice == 3 -> send `"exit"` and break.
  4. Read expression string `expr` from user and send() to server.
  5. Wait with recv() for server's computed result and display it.
  6. Close socket and clean up Winsock.
================================================================================
*/

#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const char* SERVER_IP = "127.0.0.1";
const int PORT = 5000;

int main() {
    // [BLOCK 1] Initialize Winsock, create TCP socket, and connect to 127.0.0.1:5000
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
        cout << "Connection failed! Start server first.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "\n========== TCP CALCULATOR CLIENT ==========\n";
    cout << "Connected to server!\n";

    // [BLOCK 2] Menu-driven loop: send expression and print result until user chooses 3
    while (true) {
        cout << "\n===== CALCULATOR MENU =====\n";
        cout << "1. Arithmetic (+, -, *, /)\n";
        cout << "2. Trigonometry (sin, cos, tan)\n";
        cout << "3. Exit\n";
        cout << "Enter choice: ";

        string ch;
        if (!getline(cin, ch) || ch == "3") {
            send(sock, "exit", 4, 0);
            cout << "Exited.\n";
            break;
        }
        if (ch != "1" && ch != "2") {
            cout << "Invalid choice!\n";
            continue;
        }

        string expr;
        if (ch == "1") cout << "Enter expression (e.g., 10 + 5): ";
        else cout << "Enter function and angle in degrees (e.g., sin 30): ";
        getline(cin, expr);
        if (expr.empty()) continue;

        send(sock, expr.c_str(), (int)expr.size(), 0);

        char buf[256] = {0};
        int n = recv(sock, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        cout << "Result = " << buf << "\n";
    }

    // [BLOCK 3] Close socket and clean up Winsock
    closesocket(sock);
    WSACleanup();
    return 0;
}
