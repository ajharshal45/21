
/*
================================================================================
ASSIGNMENT 19: UDP Multithreaded Chat - CLIENT (Peer 2)

HOW TO COMPILE & RUN:
  Compile : g++ UDP_Chat_Client.cpp -o UDP_Chat_Client.exe -lws2_32
  Run     : Start UDP_Chat_Server.exe FIRST in Terminal 1, then in Terminal 2:
            .\UDP_Chat_Client.exe
            Send the FIRST message from this Client window, then chat both ways!
            Type 'exit' in both windows to quit.
  Wireshark Filter: udp.port == 5004

PSEUDOCODE:
  1. Initialize Winsock and create UDP socket.
  2. Configure target server address `srv` (127.0.0.1:5004).
  3. Bind local socket to port 0 (auto-assign free port) so receiveLoop can listen immediately.
  4. Launch background thread `receiveLoop(&sock)`:
       - Continuously recvfrom() messages from server and print them.
  5. In main thread, loop reading keyboard input and sending to `srv` via sendto().
  6. Close socket, release thread handle, and clean up Winsock.
================================================================================
*/

#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const char* SERVER_IP = "127.0.0.1";
const int PORT = 5004;

// [BLOCK 1] Background thread: continuously receive UDP datagrams from server
DWORD WINAPI receiveLoop(LPVOID arg) {
    SOCKET sock = *(SOCKET*)arg;
    char buf[1024];

    while (true) {
        sockaddr_in from{};
        int len = sizeof(from);
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &len);
        if (n <= 0) break;

        buf[n] = '\0';
        cout << "\nServer: " << buf << "\nYou: " << flush;
    }
    return 0;
}

int main() {
    // [BLOCK 2] Initialize Winsock and create UDP socket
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

    // [BLOCK 3] Set server destination and bind local ephemeral port (0) so receiveLoop can listen
    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr(SERVER_IP);
    srv.sin_port = htons(PORT);

    // Bind local ephemeral port so receiveLoop can listen immediately
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = INADDR_ANY;
    local.sin_port = 0;
    bind(sock, (sockaddr*)&local, sizeof(local));

    // [BLOCK 4] Start background receive thread and run main send loop
    cout << "\n========== UDP MULTITHREADED CHAT CLIENT ==========\n";
    cout << "UDP Chat Client ready! Type 'exit' to quit.\n\n";

    HANDLE hThread = CreateThread(NULL, 0, receiveLoop, &sock, 0, NULL);

    string msg;
    while (true) {
        cout << "You: ";
        if (!getline(cin, msg) || msg == "exit") break;
        if (msg.empty()) continue;

        sendto(sock, msg.c_str(), (int)msg.size(), 0, (sockaddr*)&srv, sizeof(srv));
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
      Clean up Winsock.
      Exit program.

4. Create server address structure.
      Set address family to IPv4.
      Set server IP to 127.0.0.1.
      Set server port to 5004.

5. Create local address structure.
      Set address family to IPv4.
      Set local IP to INADDR_ANY.
      Set local port to 0.

6. Bind the socket to the local address.

7. Display client started message.

8. Create a RECEIVING THREAD:

      a. Continuously receive messages using recvfrom().
      b. If receiving fails:
             Exit receiving loop.
      c. Add null character at the end of received data.
      d. Display the server's message.

9. In the MAIN THREAD:

      a. Repeat:
             i.   Read message from client user.
             ii.  If message is "exit":
                      Stop the loop.
             iii. If message is empty:
                      Continue.
             iv.  Send message using sendto()
                  to the server's IP and port.

10. Close the socket.

11. Close the thread handle.

12. Clean up Winsock using WSACleanup().

STOP*/
