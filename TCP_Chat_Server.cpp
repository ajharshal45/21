
/*
================================================================================
ASSIGNMENT 18: TCP Multithreaded Chat - SERVER (Peer 1)

HOW TO COMPILE & RUN:
  Compile : g++ TCP_Chat_Server.cpp -o TCP_Chat_Server.exe -lws2_32
  Run     : Run THIS program FIRST in Terminal 1:
            .\TCP_Chat_Server.exe
            Then run TCP_Chat_Client.exe in Terminal 2. Type 'exit' to quit.
  Wireshark Filter: tcp.port == 5003

PSEUDOCODE:
  1. Initialize Winsock, create TCP socket, bind() to port 5003, and listen().
  2. Accept incoming client connection via accept() -> connected socket `cli`.
  3. Launch background thread `receiveLoop(&cli)`:
       - Continuously recv() messages from client and print them.
  4. In main thread, loop reading keyboard input via getline():
       - If "exit" -> break; else send() message on `cli`.
  5. Close sockets, release thread handle, and clean up Winsock.
================================================================================
*/

#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5003;

// [BLOCK 1] Background thread: continuously receive and print messages from client
DWORD WINAPI receiveLoop(LPVOID arg) {
    SOCKET sock = *(SOCKET*)arg;
    char buf[1024];

    while (true) {
        int n = recv(sock, buf, sizeof(buf) - 1, 0);
        if (n <= 0) {
            cout << "\nClient disconnected.\n";
            break;
        }
        buf[n] = '\0';
        cout << "\nClient: " << buf << "\nYou: " << flush;
    }
    return 0;
}

int main() {
    // [BLOCK 2] Initialize Winsock, create TCP socket, bind port 5003, and listen
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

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

    cout << "\n========== TCP MULTITHREADED CHAT SERVER ==========\n";
    cout << "TCP Chat Server waiting on port " << PORT << "...\n";

    // [BLOCK 3] Accept client connection and spawn receive thread
    SOCKET cli = accept(srv, NULL, NULL);
    if (cli == INVALID_SOCKET) {
        cout << "Accept failed!\n";
        closesocket(srv);
        WSACleanup();
        return 1;
    }

    cout << "Client connected! Type messages (type 'exit' to quit).\n\n";

    HANDLE hThread = CreateThread(NULL, 0, receiveLoop, &cli, 0, NULL);

    // [BLOCK 4] Main thread send loop until user types "exit"
    string msg;
    while (true) {
        cout << "You: ";
        if (!getline(cin, msg) || msg == "exit") break;
        if (msg.empty()) continue;

        send(cli, msg.c_str(), (int)msg.size(), 0);
    }

    // [BLOCK 5] Close sockets, release thread handle, and clean up Winsock
    closesocket(cli);
    closesocket(srv);
    if (hThread != NULL) CloseHandle(hThread);
    WSACleanup();
    return 0;
}
