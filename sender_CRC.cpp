
/*
================================================================================
EXPERIMENT 4: CRC Error Detection - SENDER (Peer 1)

HOW TO COMPILE & RUN:
  Compile : g++ sender_CRC.cpp -o sender_CRC.exe -lws2_32
  Run     : Start receiver_CRC.exe FIRST in Terminal 1, then in Terminal 2:
            .\sender_CRC.exe
  Input   : Binary data (e.g., 1101011011), generator (e.g., 10011), flip bit (0)
  Wireshark Filter: udp.port == 9004

PSEUDOCODE:
  1. Read binary `data` and generator polynomial `gen`.
  2. Append (len(gen) - 1) zeros to `data` and compute modulo-2 XOR remainder `crc`.
  3. Form `codeword = data + crc`.
  4. Optionally flip 1 bit at user-chosen position to simulate channel noise.
  5. Send `"codeword gen"` over UDP to 127.0.0.1:9004 via sendto().
  6. Receive ACK/NACK reply from receiver and display it.
================================================================================
*/

#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const char* SERVER_IP = "127.0.0.1";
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
    // [BLOCK 2] Initialize Winsock and read binary data + generator
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    string data, gen;
    cout << "\n========== CRC SENDER ==========\n";
    cout << "Enter binary data (e.g., 1101011011): ";
    cin >> data;
    cout << "Enter generator (e.g., 10011): ";
    cin >> gen;

    if (data.empty() || gen.size() < 2) {
        cout << "Invalid data or generator!\n";
        WSACleanup();
        return 1;
    }

    // [BLOCK 3] Calculate CRC remainder, append to data, and optionally flip a bit
    string crc = xorDiv(data + string(gen.size() - 1, '0'), gen);
    string codeword = data + crc;
    cout << "CRC: " << crc << " | Codeword: " << codeword << "\n";

    int flip = 0;
    cout << "Flip bit position (1-" << codeword.size() << ", or 0 for none): ";
    cin >> flip;
    if (flip >= 1 && flip <= (int)codeword.size())
        codeword[flip - 1] = (codeword[flip - 1] == '0') ? '1' : '0';

    // [BLOCK 4] Send codeword + generator over UDP and wait for ACK/NACK
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr(SERVER_IP);
    srv.sin_port = htons(PORT);

    string payload = codeword + " " + gen;
    sendto(sock, payload.c_str(), (int)payload.size(), 0, (sockaddr*)&srv, sizeof(srv));

    char buf[128] = {0};
    sockaddr_in from{};
    int len = sizeof(from);
    int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &len);
    if (n > 0) cout << "Receiver replied: " << buf << "\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
