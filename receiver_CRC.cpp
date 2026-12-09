
/*
================================================================================
EXPERIMENT 4: CRC Error Detection - RECEIVER (Peer 2)

HOW TO COMPILE & RUN:
  Compile : g++ receiver_CRC.cpp -o receiver_CRC.exe -lws2_32
  Run     : Run THIS program FIRST in Terminal 1:
            .\receiver_CRC.exe
            Then run sender_CRC.exe in Terminal 2.
  Wireshark Filter: udp.port == 9004

PSEUDOCODE:
  1. Start Winsock, create UDP socket, and bind() to port 9004.
  2. Receive `"frame gen"` string from sender via recvfrom().
  3. Compute modulo-2 XOR division remainder `rem = xorDiv(frame, gen)`.
  4. If `rem` contains any '1' -> error detected (reply NACK); else reply ACK.
  5. Send ACK/NACK back to sender and close socket.
================================================================================
*/

#include <iostream>
#include <sstream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 9004;

// [BLOCK 1] Modulo-2 XOR binary division returning the CRC remainder
string xorDiv(string data, const string& gen) {
    int n = (int)data.size(), m = (int)gen.size();
    for (int i = 0; i <= n - m; i++) {
        if (data[i] == '1') {
            for (int j = 0; j < m; j++)
                data[i + j] = (data[i + j] == gen[j]) ? '0' : '1';
        }
    }
    return data.substr(n - m + 1);
}

int main() {
    // [BLOCK 2] Initialize Winsock, create UDP socket, and bind to port 9004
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

    sockaddr_in addr{}, cli{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Bind failed! Port may already be in use.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "\n========== CRC RECEIVER ==========\n";
    cout << "Listening on UDP port " << PORT << "...\n";

    // [BLOCK 3] Receive codeword + generator, verify remainder, and reply ACK/NACK
    char buf[512] = {0};
    int len = sizeof(cli);
    int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&cli, &len);
    if (n > 0) {
        string frame, gen;
        stringstream ss(buf);
        if ((ss >> frame >> gen) && gen.size() >= 2 && frame.size() >= gen.size()) {
            string rem = xorDiv(frame, gen);
            bool err = (rem.find('1') != string::npos);
            cout << "Received Frame: " << frame << " | Remainder: " << rem << "\n";

            string reply = err ? "NACK: Error Detected" : "ACK: No Error";
            cout << reply << "\n";
            sendto(sock, reply.c_str(), (int)reply.size(), 0, (sockaddr*)&cli, len);
        } else {
            cout << "Invalid frame or generator received!\n";
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
