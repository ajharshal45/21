
/*
================================================================================
ASSIGNMENT 17: Wireshark Packet Format Analyzer (Ethernet, IPv4, TCP, UDP)

HOW TO COMPILE & RUN:
  Compile : g++ Packet_Analyzer.cpp -o Packet_Analyzer.exe
  Capture : In Wireshark, export packets via:
            File -> Save As -> "Wireshark/tcpdump/... - pcap (*.pcap)"
  Run     : .\Packet_Analyzer.exe
  Input   : Enter path to the saved .pcap file

PSEUDOCODE:
  1. Open `.pcap` file in binary mode (`ios::binary`).
  2. Read 24-byte Global Header and check magic number == 0xA1B2C3D4.
  3. While 16-byte Packet Header can be read:
       - Extract captured packet length `inclLen` (bytes 8..11) and read `data`.
       - [Ethernet] Bytes 0..5 = Dst MAC, 6..11 = Src MAC, 12..13 = EtherType.
       - If EtherType == 0x0800 (IPv4):
           - [IPv4] Header starts at byte 14; `ihl = (ip[0] & 0x0F) * 4`.
             Protocol at ip[9], Src IP at ip+12, Dst IP at ip+16.
           - Layer 4 header starts at `ip + ihl`:
               - If proto == 6  -> [TCP] print Src Port, Dst Port.
               - If proto == 17 -> [UDP] print Src Port, Dst Port, Length.
  4. Print total packet count and exit.
================================================================================
*/

// Export capture in Wireshark as: File -> Save As -> "Wireshark/tcpdump/... - pcap (*.pcap)"
#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip>
#include <string>
#include <cstdint>
using namespace std;

// [BLOCK 1] Byte-reading and formatting helpers for MAC and IPv4 addresses
uint16_t read16BE(const uint8_t* p) {
    return (uint16_t)((p[0] << 8) | p[1]);
}

uint32_t read32LE(const uint8_t* p) {
    return (uint32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24));
}

void printMAC(const uint8_t* p) {
    for (int i = 0; i < 6; i++)
        cout << hex << setw(2) << setfill('0') << (int)p[i] << (i < 5 ? ":" : "");
    cout << dec;
}

void printIP(const uint8_t* p) {
    cout << (int)p[0] << "." << (int)p[1] << "." << (int)p[2] << "." << (int)p[3];
}

int main() {
    cout << "\n========== WIRESHARK PACKET ANALYZER ==========\n";

    // [BLOCK 2] Open .pcap file in binary mode and verify 24-byte Global Header
    string filename;
    cout << "Enter .pcap file path: ";
    getline(cin, filename);

    if (filename.size() >= 2 && filename.front() == '"' && filename.back() == '"')
        filename = filename.substr(1, filename.size() - 2);

    ifstream in(filename.c_str(), ios::binary);
    if (!in) {
        cout << "Cannot open file!\n";
        return 1;
    }

    uint8_t globalHdr[24];
    if (!in.read((char*)globalHdr, 24) || read32LE(globalHdr) != 0xA1B2C3D4u) {
        cout << "Invalid .pcap file! (Save in Wireshark as .pcap, not .pcapng)\n";
        return 1;
    }

    // [BLOCK 3] Loop reading 16-byte packet headers and raw packet bytes
    int pktNo = 0;
    uint8_t pktHdr[16];
    while (in.read((char*)pktHdr, 16)) {
        uint32_t inclLen = read32LE(pktHdr + 8);
        if (inclLen == 0 || inclLen > 65535) break;

        vector<uint8_t> data(inclLen);
        if (!in.read((char*)data.data(), inclLen)) break;
        pktNo++;

        if (inclLen < 14) continue;
        cout << "\n=== Packet #" << pktNo << " (" << inclLen << " bytes) ===\n";

        // [BLOCK 4] Decode Layer 2 (Ethernet), Layer 3 (IPv4), and Layer 4 (TCP / UDP)
        // 1. Ethernet Header (14 bytes)
        cout << "[Ethernet] Dst MAC: "; printMAC(&data[0]);
        cout << " | Src MAC: "; printMAC(&data[6]);
        uint16_t etherType = read16BE(&data[12]);
        cout << " | Type: 0x" << hex << setw(4) << setfill('0') << etherType << dec << "\n";

        if (etherType != 0x0800 || inclLen < 34) continue; // Not IPv4

        // 2. IPv4 Header (20+ bytes)
        const uint8_t* ip = &data[14];
        int ihl = (ip[0] & 0x0F) * 4;
        if (ihl < 20 || inclLen < (uint32_t)(14 + ihl)) continue;

        uint8_t proto = ip[9];
        cout << "[IPv4]     Src IP: "; printIP(ip + 12);
        cout << " | Dst IP: "; printIP(ip + 16);
        cout << " | Protocol: " << (int)proto << "\n";

        const uint8_t* l4 = ip + ihl;

        // 3. TCP (6) or 4. UDP (17)
        if (proto == 6 && inclLen >= (uint32_t)(14 + ihl + 20)) {
            cout << "[TCP]      Src Port: " << read16BE(l4)
                 << " | Dst Port: " << read16BE(l4 + 2) << "\n";
        } else if (proto == 17 && inclLen >= (uint32_t)(14 + ihl + 8)) {
            cout << "[UDP]      Src Port: " << read16BE(l4)
                 << " | Dst Port: " << read16BE(l4 + 2)
                 << " | Length: " << read16BE(l4 + 4) << "\n";
        }
    }

    cout << "\nTotal packets analyzed: " << pktNo << "\n";
    return 0;
}
