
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

    std::vector<int8_t> buffer; // holds packet data until full which triggers it to send out

    int16_t convertPCM(float sample);

    uint16_t convertu14b(int16_t sample); // convert our 16 bit signed PCM I and Q samples to 14 bit unsigned so our fpga can load onto the DAC easier. Its still 16 bit just to make it byte aligned and easier for fpga. Lowest 2 bits are dropped (set to 0)

public:
    // Constructor
    EthernetTransmitter(uint8_t packetHeader, uint16_t packetSize);

    // put samples into buffer for ethernet to send out
    void addAudioSample(float sampleLeft, float sampleRight); // expects left and right samples from -1 to 1, Only used for streaming audio samples

    void addPacketData(uint8_t data); // add whatever you want to a packet, this is 1 byte

    void sendIQPacket(const int16_t* samples, size_t pairCount); // send a packet out with iq samples
    void sendPacket(); // force send the packet with whatever data is currently in the buffer, also called internally when buffer is full
};

#endif // SDR_CAPSTONE_ETHERNETTRANSMITTER_H
