
/*
================================================================================
ASSIGNMENT 18: TCP Multithreaded Chat - CLIENT (Peer 2)

HOW TO COMPILE & RUN:
  Compile : g++ TCP_Chat_Client.cpp -o TCP_Chat_Client.exe -lws2_32
  Run     : Start TCP_Chat_Server.exe FIRST in Terminal 1, then in Terminal 2:
            .\TCP_Chat_Client.exe
            Type messages freely in either window; type 'exit' to quit.
  Wireshark Filter: tcp.port == 5003

PSEUDOCODE:
  1. Initialize Winsock, create TCP socket, and connect() to 127.0.0.1:5003.
  2. Launch background thread `receiveLoop(&sock)`:
       - Continuously recv() messages from server and print them.
  3. In main thread, loop reading keyboard input via getline():
       - If "exit" -> break; else send() message on `sock`.
  4. Close socket, release thread handle, and clean up Winsock.
================================================================================
*/

#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const char* SERVER_IP = "127.0.0.1";
const int PORT = 5003;

// [BLOCK 1] Background thread: continuously receive and print messages from server
DWORD WINAPI receiveLoop(LPVOID arg) {
    SOCKET sock = *(SOCKET*)arg;
    char buf[1024];

    while (true) {
        int n = recv(sock, buf, sizeof(buf) - 1, 0);
        if (n <= 0) {
            cout << "\nServer disconnected.\n";
            break;
        }
        buf[n] = '\0';
        cout << "\nServer: " << buf << "\nYou: " << flush;
    }
    return 0;
}

int main() {
    // [BLOCK 2] Initialize Winsock, create TCP socket, and connect to 127.0.0.1:5003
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

    // [BLOCK 3] Start background receive thread
    cout << "\n========== TCP MULTITHREADED CHAT CLIENT ==========\n";
    cout << "Connected to TCP Chat Server! Type messages (type 'exit' to quit).\n\n";

    HANDLE hThread = CreateThread(NULL, 0, receiveLoop, &sock, 0, NULL);

    // [BLOCK 4] Main thread send loop until user types "exit"
    string msg;
    while (true) {
        cout << "You: ";
        if (!getline(cin, msg) || msg == "exit") break;
        if (msg.empty()) continue;

        send(sock, msg.c_str(), (int)msg.size(), 0);
    }

    // [BLOCK 5] Close socket, release thread handle, and clean up Winsock
    closesocket(sock);
    if (hThread != NULL) CloseHandle(hThread);
    WSACleanup();
    return 0;
}
