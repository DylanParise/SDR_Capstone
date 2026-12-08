#include "EthernetReceiver.h"

#include <cstring>
#include <iostream>
#include <stdexcept>

// Constructor
EthernetReceiver::EthernetReceiver(uint8_t packetHeader, uint16_t port, int timeoutMs) : packetHeader(packetHeader) {

    buffer.resize(2048); // bigger than any packet we expect (max UDP payload here is 1472)

    #ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) throw std::runtime_error("WSAStartup failed");
    #endif

    s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == INVALID_SOCKET) throw std::runtime_error("socket() failed");

    // make socket receive buffer bigger so bursts aren't dropped while we're busy processing
    int rBuf = 4 * 1024 * 1024; // 4MB
    if (setsockopt(s, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char*>(&rBuf), sizeof rBuf) != 0) {
        throw std::runtime_error("setsockopt(SO_RCVBUF) failed");
    }

    // receive timeout so receiveIQPacket() doesn't block forever if the FPGA stops sending
    #ifdef _WIN32
        DWORD tv = static_cast<DWORD>(timeoutMs);
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&tv), sizeof tv);
    #else
        timeval tv{};
        tv.tv_sec  = timeoutMs / 1000;
        tv.tv_usec = (timeoutMs % 1000) * 1000;
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&tv), sizeof tv);
    #endif

    // print size of socket buffer
    #ifdef _WIN32
        int actual = 0;
        int len = sizeof actual;
    #else
        int actual = 0;
        socklen_t len = sizeof actual;
    #endif
    getsockopt(s, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<char*>(&actual), &len);
    std::cout << "socket receive buffer: " << actual << " bytes" << std::endl;

    // listen on all interfaces at the given port
    std::memset(&local, 0, sizeof local);
    local.sin_family = AF_INET;
    local.sin_port = htons(port);
    local.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(s, reinterpret_cast<const sockaddr*>(&local), sizeof local) != 0) {
        throw std::runtime_error("bind() failed - is another program using this port?");
    }
}

// Destructor
EthernetReceiver::~EthernetReceiver() {
    CLOSE_SOCKET(s);
    #ifdef _WIN32
        WSACleanup();
    #endif
}

// receive one raw packet into buffer
int EthernetReceiver::receivePacket() {
    int r = recvfrom(s,
            reinterpret_cast<char*>(buffer.data()),  // where to put the bytes
            static_cast<int>(buffer.size()),         // max bytes
            0,
            nullptr,                                 // we don't care who sent it
            nullptr);

    if (r == SOCKET_ERROR) {
        return 0; // timeout (or error): nothing received
    }

    return r;
}

// receive one IQ packet and append its samples
size_t EthernetReceiver::receiveIQPacket(std::vector<std::complex<float>>& samples) {
    int bytes = this->receivePacket();
    if (bytes == 0) return 0; // nothing arrived before the timeout

    // header = 4 bytes: [type][reserved][seq lo][seq hi], then 4 bytes per IQ pair
    if (bytes < 8 || buffer[0] != packetHeader || (bytes - 4) % 4 != 0) {
        badPackets++;
        return 0;
    }

    packetsReceived++;

    // check sequence number for lost packets
    uint16_t sequence = static_cast<uint16_t>(buffer[2] | (buffer[3] << 8));
    if (haveSequence && sequence != expectedSequence) {
        packetsLost += static_cast<uint16_t>(sequence - expectedSequence); // handles wraparound
    }
    expectedSequence = static_cast<uint16_t>(sequence + 1);
    haveSequence = true;

    // unpack IQ pairs: I lo, I hi, Q lo, Q hi (16-bit signed)
    size_t pairCount = static_cast<size_t>(bytes - 4) / 4;

    for (size_t pair = 0; pair < pairCount; pair++) {
        size_t k = 4 + pair * 4; // byte position of this pair

        int16_t i = static_cast<int16_t>(buffer[k]     | (buffer[k + 1] << 8));
        int16_t q = static_cast<int16_t>(buffer[k + 2] | (buffer[k + 3] << 8));

        // scale to about -1..1 like the float samples the rest of the pipeline uses
        samples.emplace_back(i / 32768.0f, q / 32768.0f);
    }

    return pairCount;
}