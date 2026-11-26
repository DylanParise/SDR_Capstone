#ifndef SDR_CAPSTONE_ETHERNETRECEIVER_H
#define SDR_CAPSTONE_ETHERNETRECEIVER_H

#include <complex>
#include <cstdint>
#include <vector>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    using socket_t = SOCKET;
#define CLOSE_SOCKET closesocket
//inline int lastSocketError() { return WSAGetLastError(); }
#else
    #include <sys/socket.h>
    #include <sys/time.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <cerrno>
    using socket_t = int;
    #define INVALID_SOCKET (-1)
    #define SOCKET_ERROR   (-1)
    #define CLOSE_SOCKET   close
    //inline int lastSocketError() { return errno; }
#endif

class EthernetReceiver {
private:
    socket_t s;
    sockaddr_in local{};

    uint8_t packetHeader;          // expected first byte (0x04 = processed IQ from the FPGA)

    std::vector<uint8_t> buffer;   // holds the most recently received packet

    // sequence tracking (FPGA puts a 16-bit counter in bytes 2-3)
    bool     haveSequence = false;
    uint16_t expectedSequence = 0;

    // stats
    uint64_t packetsReceived = 0;
    uint64_t packetsLost = 0;      // gaps in the sequence number
    uint64_t badPackets = 0;       // wrong header or wrong size

    int receivePacket();           // receive one raw packet into buffer, returns bytes (0 on timeout)

public:
    // Constructor: listen on this UDP port; timeoutMs = how long a receive waits before giving up
    EthernetReceiver(uint8_t packetHeader, uint16_t port, int timeoutMs = 100);
    ~EthernetReceiver();

    // Wait for the next IQ packet and APPEND its samples to 'samples'.
    // Samples are scaled to about -1..1. Returns number of IQ pairs added (0 on timeout or bad packet).
    size_t receiveIQPacket(std::vector<std::complex<float>>& samples);

    uint64_t getPacketsReceived() const { return packetsReceived; }
    uint64_t getPacketsLost()     const { return packetsLost; }
    uint64_t getBadPackets()      const { return badPackets; }
};

#endif // SDR_CAPSTONE_ETHERNETRECEIVER_H