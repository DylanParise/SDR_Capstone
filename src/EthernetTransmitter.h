
#ifndef SDR_CAPSTONE_ETHERNETTRANSMITTER_H
#define SDR_CAPSTONE_ETHERNETTRANSMITTER_H

#include <cstdint>
#include <array>
#include <vector>
#include <cstring>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    using socket_t = SOCKET;
    #define CLOSE_SOCKET closesocket
    inline int lastSocketError() { return WSAGetLastError(); }
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <cerrno>
    using socket_t = int;
    #define INVALID_SOCKET (-1)
    #define SOCKET_ERROR   (-1)
    #define CLOSE_SOCKET   close
    inline int lastSocketError() { return errno; }
#endif

class EthernetTransmitter {
private:
    bool enabled;

    socket_t s;
    sockaddr_in dest{};

    uint8_t packetHeader; // custom first byte header in the ethernet packet (our fpga takes 0x01 for audio or 0x02 for control to be valid)
    uint16_t packetSize; // ethernet packet payload size ( minus the first byte for header - max should be 1471 )

    std::vector<int8_t> audioBuffer; // only used if the transmitter is set to audio mode

    int16_t convertPCM(float sample);

public:
    // Constructor
    EthernetTransmitter(uint8_t packetHeader, uint16_t packetSize);

    // put samples into buffer for ethernet to send out
    void addSample(float sampleLeft, float sampleRight); // expects left and right samples from -1 to 1
};

#endif // SDR_CAPSTONE_ETHERNETTRANSMITTER_H
