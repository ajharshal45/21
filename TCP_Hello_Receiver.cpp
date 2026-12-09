
/*
================================================================================
EXPERIMENT 10 (a & b): TCP Say Hello & File Transfer - SERVER / RECEIVER

HOW TO COMPILE & RUN:
  Compile : g++ TCP_Hello_Receiver.cpp -o TCP_Hello_Receiver.exe -lws2_32
  Run     : Run THIS program FIRST in Terminal 1:
            .\TCP_Hello_Receiver.exe
            Then run TCP_Hello_Sender.exe in Terminal 2.
  Wireshark Filter: tcp.port == 5000

PSEUDOCODE:
  1. Initialize Winsock, create TCP socket, bind() to port 5000, and listen().
  2. Accept one client connection via accept() -> returns connected socket `cli`.
  3. Read 1-byte option (`choice`) from `cli`:
       - If '1': recv() client greeting, print it, and send() "Hello from Server!".
       - If '2': open "received_sample.txt" in binary mode, loop recv() until
         connection closes (n <= 0), writing every chunk to file.
  4. Close sockets and clean up Winsock.
================================================================================
*/

#include <iostream>
#include <fstream>
#include <cstring>
#include <winsock2.h>
using namespace std;

const int PORT = 5000;

int main() {
    // [BLOCK 1] Initialize Winsock, create TCP socket, bind port 5000, and listen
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

    cout << "\n========== TCP RECEIVER ==========\n";
    cout << "TCP Server waiting on port " << PORT << "...\n";

    // [BLOCK 2] Accept incoming client connection
    SOCKET cli = accept(srv, NULL, NULL);
    if (cli == INVALID_SOCKET) {
        cout << "Accept failed!\n";
        closesocket(srv);
        WSACleanup();
        return 1;
    }

    // [BLOCK 3] Read 1-byte mode ('1' = Say Hello, '2' = File Transfer) and handle it
    char choice = 0;
    if (recv(cli, &choice, 1, 0) > 0) {
        if (choice == '1') {
            char buf[1024] = {0};
            int n = recv(cli, buf, sizeof(buf) - 1, 0);
            if (n > 0) cout << "Client says: " << buf << "\n";

            const char* reply = "Hello from Server!";
            send(cli, reply, (int)strlen(reply), 0);
        }
        else if (choice == '2') {
            ofstream out("received_sample.txt", ios::binary);
            char buf[4096];
            int n;
            while ((n = recv(cli, buf, sizeof(buf), 0)) > 0) {
                out.write(buf, n);
            }
            out.close();
            cout << "File received and saved as received_sample.txt\n";
        }
        else {
            cout << "Invalid option!\n";
        }
    }

    // [BLOCK 4] Close client & server sockets and clean up Winsock
    closesocket(cli);
    closesocket(srv);
    WSACleanup();
    return 0;
}
