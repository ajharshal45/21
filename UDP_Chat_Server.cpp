
/*
================================================================================
ASSIGNMENT 19: UDP Multithreaded Chat - SERVER (Peer 1)

HOW TO COMPILE & RUN:
  Compile : g++ UDP_Chat_Server.cpp -o UDP_Chat_Server.exe -lws2_32
  Run     : Run THIS program FIRST in Terminal 1:
            .\UDP_Chat_Server.exe
            Then run UDP_Chat_Client.exe in Terminal 2.
            NOTE: Send the FIRST message from the Client so Server learns its address!
            Type 'exit' in both windows to quit.
  Wireshark Filter: udp.port == 5004

PSEUDOCODE:
  1. Initialize Winsock, create UDP socket, and bind() to port 5004.
  2. Launch background thread `receiveLoop(&sock)`:
       - Continuously recvfrom() datagrams into `buf` and capture sender `cliAddr`.
       - Set `hasClient = true` and print client message.
  3. In main thread, loop reading keyboard input via getline():
       - If "exit" -> break.
       - If `hasClient` is true -> sendto() message to `cliAddr`; else prompt to wait.
  4. Close socket, release thread handle, and clean up Winsock.
================================================================================
*/

#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5004;

sockaddr_in cliAddr{};
bool hasClient = false;

// [BLOCK 1] Background thread: receive UDP datagrams and save client address
DWORD WINAPI receiveLoop(LPVOID arg) {
    SOCKET sock = *(SOCKET*)arg;
    char buf[1024];

    while (true) {
        int len = sizeof(cliAddr);
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&cliAddr, &len);
        if (n <= 0) break;

        hasClient = true;
        buf[n] = '\0';
        cout << "\nClient: " << buf << "\nYou: " << flush;
    }
    return 0;
}

int main() {
    // [BLOCK 2] Initialize Winsock, create UDP socket, and bind to port 5004
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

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

    // [BLOCK 3] Launch background receive thread
    cout << "\n========== UDP MULTITHREADED CHAT SERVER ==========\n";
    cout << "Listening on port " << PORT << " (wait for client's first message)...\n";
    cout << "Type 'exit' to quit.\n\n";

    HANDLE hThread = CreateThread(NULL, 0, receiveLoop, &sock, 0, NULL);

    // [BLOCK 4] Main thread send loop (requires client's first message so cliAddr is known)
    string msg;
    while (true) {
        cout << "You: ";
        if (!getline(cin, msg) || msg == "exit") break;
        if (msg.empty()) continue;

        if (hasClient) {
            sendto(sock, msg.c_str(), (int)msg.size(), 0, (sockaddr*)&cliAddr, sizeof(cliAddr));
        } else {
            cout << "(Waiting for client to send a message first)\n";
        }
    }

    // [BLOCK 5] Close socket, release thread handle, and clean up Winsock
    closesocket(sock);
    if (hThread != NULL) CloseHandle(hThread);
    WSACleanup();
    return 0;
}

/*START

1. Initialize Winsock using WSAStartup().

2. Create a UDP socket using socket().

3. If socket creation fails:
      Display error.
      Exit program.

4. Create server address structure.
      Set address family to IPv4.
      Set IP address to INADDR_ANY.
      Set port number to 5004.

5. Bind the socket to the server address using bind().

6. If binding fails:
      Display error.
      Close socket.
      Clean up Winsock.
      Exit program.

7. Display server started message.

8. Create a RECEIVING THREAD:

      a. Continuously receive messages using recvfrom().
      b. Store the client's address in cliAddr.
      c. If receiving fails:
             Exit receiving loop.
      d. Set hasClient = TRUE.
      e. Add null character at the end of received data.
      f. Display the client's message.

9. In the MAIN THREAD:

      a. Repeat:
             i.   Read message from server user.
             ii.  If message is "exit":
                      Stop the loop.
             iii. If message is empty:
                      Continue.
             iv.  If hasClient is TRUE:
                      Send message using sendto()
                      to the client's address.
             v.   Otherwise:
                      Display waiting for client message.

10. Close the socket.

11. Close the thread handle.

12. Clean up Winsock using WSACleanup().

STOP
*/