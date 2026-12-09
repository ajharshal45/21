
/*
================================================================================
ASSIGNMENT 11 (a & b): TCP Arithmetic & Trigonometry Calculator - SERVER

HOW TO COMPILE & RUN:
  Compile : g++ TCP_Calculator_Server.cpp -o TCP_Calculator_Server.exe -lws2_32
  Run     : Run THIS program FIRST in Terminal 1:
            .\TCP_Calculator_Server.exe
            Then run TCP_Calculator_Client.exe in Terminal 2.
  Wireshark Filter: tcp.port == 5000

PSEUDOCODE:
  1. Initialize Winsock, create TCP socket, bind() to port 5000, and listen().
  2. Accept incoming client connection via accept() -> socket `cli`.
  3. Loop reading expression string `buf` via recv():
       - If client disconnected or sent `"exit"` -> break.
       - If first non-space char is a letter -> parse `func deg` (11b Trig:
         sin/cos/tan, converting degrees to radians = deg * PI / 180).
       - Else -> parse `a op b` (11a Arithmetic: +, -, *, /, checking div-by-0).
       - Format numeric result (or error message) and send() back to client.
  4. Close sockets and clean up Winsock.
================================================================================
*/

#include <iostream>
#include <sstream>
#include <string>
#include <cstring>
#include <cmath>
#include <cctype>
#include <winsock2.h>
using namespace std;

const int PORT = 5000;
const double PI = 3.14159265358979323846;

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

    cout << "\n========== TCP CALCULATOR SERVER ==========\n";
    cout << "Calculator Server listening on port " << PORT << "...\n";

    // [BLOCK 2] Accept client connection
    SOCKET cli = accept(srv, NULL, NULL);
    if (cli == INVALID_SOCKET) {
        cout << "Accept failed!\n";
        closesocket(srv);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    // [BLOCK 3] Loop receiving expressions, computing Arithmetic/Trigonometry, and replying
    char buf[256];
    while (true) {
        memset(buf, 0, sizeof(buf));
        int n = recv(cli, buf, sizeof(buf) - 1, 0);
        if (n <= 0 || string(buf) == "exit") {
            cout << "Client disconnected.\n";
            break;
        }

        stringstream ss(buf);
        ss >> ws;
        string reply;
        double res = 0;

        if (isalpha((unsigned char)ss.peek())) {
            // 11b: Trigonometry (e.g., sin 30)
            string func;
            double deg = 0;
            if (!(ss >> func >> deg)) {
                reply = "Error: Use sin, cos, or tan <degrees>";
            } else {
                double rad = deg * PI / 180.0;
                if (func == "sin") res = sin(rad);
                else if (func == "cos") res = cos(rad);
                else if (func == "tan") {
                    if (fabs(cos(rad)) < 1e-9) reply = "Error: tan undefined";
                    else res = tan(rad);
                } else {
                    reply = "Error: Use sin, cos, or tan";
                }
            }
        } else {
            // 11a: Arithmetic (e.g., 10 + 5)
            double a = 0, b = 0;
            char op = 0;
            if (!(ss >> a >> op >> b)) {
                reply = "Error: Use <num1> <op> <num2>";
            } else if (op == '+') res = a + b;
            else if (op == '-') res = a - b;
            else if (op == '*') res = a * b;
            else if (op == '/') {
                if (b == 0) reply = "Error: Division by zero";
                else res = a / b;
            } else {
                reply = "Error: Unknown operator";
            }
        }

        if (reply.empty()) {
            if (fabs(res) < 1e-12) res = 0;
            ostringstream out;
            out << res;
            reply = out.str();
        }
        send(cli, reply.c_str(), (int)reply.size(), 0);
    }

    // [BLOCK 4] Close sockets and clean up Winsock
    closesocket(cli);
    closesocket(srv);
    WSACleanup();
    return 0;
}
