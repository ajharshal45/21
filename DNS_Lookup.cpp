
/*
================================================================================
ASSIGNMENT 16: DNS Lookup (URL / Domain <-> IP Address)

HOW TO COMPILE & RUN:
  Compile : g++ DNS_Lookup.cpp -o DNS_Lookup.exe -lws2_32
  Run     : .\DNS_Lookup.exe
  Menu    : 1. Forward Lookup (e.g., google.com -> IP)
            2. Reverse Lookup (e.g., 8.8.8.8 -> Hostname)
            3. Exit

PSEUDOCODE:
  1. Initialize Winsock (`WSAStartup`).
  2. Loop displaying menu: (1) Forward Lookup, (2) Reverse Lookup, (3) Exit.
  3. Forward Lookup (URL/Domain -> IP):
       - Clean input (`cleanUrlToHost`) by stripping scheme, path, and port
         (preserving IPv6 colons).
       - Call `getaddrinfo()` and print unique IPv4/IPv6 addresses + canonical name.
  4. Reverse Lookup (IP -> Hostname):
       - Parse IPv4/IPv6 string with `inet_pton()`.
       - Call `getnameinfo(..., NI_NAMEREQD)` to resolve PTR hostname.
  5. Clean up Winsock (`WSACleanup`).
================================================================================
*/

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

// [BLOCK 1] Extract hostname or IP literal from a raw URL or input string
string cleanUrlToHost(string input) {
    // Trim leading/trailing whitespace
    size_t first = input.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = input.find_last_not_of(" \t\r\n");
    input = input.substr(first, last - first + 1);

    // Strip http:// or https:// prefix if user entered a URL
    size_t scheme = input.find("://");
    if (scheme != string::npos) {
        input = input.substr(scheme + 3);
    }

    // Strip path, query, or fragment
    size_t slash = input.find('/');
    if (slash != string::npos) {
        input = input.substr(0, slash);
    }

    // Handle bracketed IPv6 literal like [::1] or [2001:db8::1]:8080
    if (!input.empty() && input[0] == '[') {
        size_t closeBracket = input.find(']');
        if (closeBracket != string::npos) {
            return input.substr(1, closeBracket - 1);
        }
    }

    // Count colons: 2+ colons means a bare IPv6 address (do not strip port)
    int colonCount = (int)count(input.begin(), input.end(), ':');
    if (colonCount == 1) {
        size_t colon = input.find(':');
        input = input.substr(0, colon);
    }

    return input;
}

// [BLOCK 2] Forward DNS Lookup: resolve Domain/URL to unique IPv4/IPv6 addresses
void lookupDomainToIP(string rawInput) {
    string host = cleanUrlToHost(rawInput);
    if (host.empty()) {
        cout << "Invalid host or URL!" << endl;
        return;
    }

    addrinfo hints{}, *res = NULL;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_CANONNAME;

    int status = getaddrinfo(host.c_str(), NULL, &hints, &res);
    if (status != 0 || res == NULL) {
        cout << "DNS lookup failed for: " << host << endl;
        return;
    }

    cout << "\n----- FORWARD DNS RESULT -----" << endl;
    cout << "Host / URL : " << host << endl;
    if (res->ai_canonname != NULL) {
        cout << "Canonical  : " << res->ai_canonname << endl;
    }

    vector<string> seenIPs;
    for (addrinfo* p = res; p != NULL; p = p->ai_next) {
        char ipStr[INET6_ADDRSTRLEN];
        string label;

        if (p->ai_family == AF_INET) {
            sockaddr_in* ipv4 = (sockaddr_in*)p->ai_addr;
            inet_ntop(AF_INET, &(ipv4->sin_addr), ipStr, sizeof(ipStr));
            label = "IPv4 Addr  : ";
        }
        else if (p->ai_family == AF_INET6) {
            sockaddr_in6* ipv6 = (sockaddr_in6*)p->ai_addr;
            inet_ntop(AF_INET6, &(ipv6->sin6_addr), ipStr, sizeof(ipStr));
            label = "IPv6 Addr  : ";
        }
        else {
            continue;
        }

        string ip(ipStr);
        if (find(seenIPs.begin(), seenIPs.end(), ip) == seenIPs.end()) {
            seenIPs.push_back(ip);
            cout << label << ip << endl;
        }
    }

    if (seenIPs.empty()) {
        cout << "No IP addresses found." << endl;
    }

    freeaddrinfo(res);
}

// [BLOCK 3] Reverse DNS Lookup: resolve IPv4/IPv6 address to Hostname (PTR record)
void lookupIPToDomain(string ipInput) {
    sockaddr_storage addr{};
    socklen_t addrLen = 0;

    sockaddr_in* ipv4 = (sockaddr_in*)&addr;
    sockaddr_in6* ipv6 = (sockaddr_in6*)&addr;

    if (inet_pton(AF_INET, ipInput.c_str(), &(ipv4->sin_addr)) == 1) {
        ipv4->sin_family = AF_INET;
        addrLen = sizeof(sockaddr_in);
    }
    else if (inet_pton(AF_INET6, ipInput.c_str(), &(ipv6->sin6_addr)) == 1) {
        ipv6->sin6_family = AF_INET6;
        addrLen = sizeof(sockaddr_in6);
    }
    else {
        cout << "Invalid IP address format!" << endl;
        return;
    }

    char host[NI_MAXHOST];
    int status = getnameinfo((sockaddr*)&addr, addrLen,
                             host, sizeof(host),
                             NULL, 0, NI_NAMEREQD);

    cout << "\n----- REVERSE DNS RESULT -----" << endl;
    cout << "IP Address : " << ipInput << endl;
    if (status == 0) {
        cout << "Hostname   : " << host << endl;
    } else {
        cout << "Hostname   : Not found (no PTR record)" << endl;
    }
}

// [BLOCK 4] Main menu loop for Forward and Reverse DNS queries
int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    cout << "\n========== DNS LOOKUP PROGRAM ==========\n";

    while (true) {
        cout << "\n===== DNS LOOKUP MENU =====" << endl;
        cout << "1. URL / Domain to IP Address (Forward Lookup)" << endl;
        cout << "2. IP Address to Hostname (Reverse Lookup)" << endl;
        cout << "3. Exit" << endl;
        cout << "Enter choice: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            string url;
            cout << "Enter URL or Domain (e.g., google.com): ";
            getline(cin, url);
            if (!url.empty()) lookupDomainToIP(url);
        }
        else if (choice == "2") {
            string ip;
            cout << "Enter IP Address (e.g., 8.8.8.8): ";
            getline(cin, ip);
            if (!ip.empty()) lookupIPToDomain(ip);
        }
        else if (choice == "3") {
            cout << "Exited." << endl;
            break;
        }
        else {
            cout << "Invalid choice!" << endl;
        }
    }

    WSACleanup();
    return 0;
}
