
#include "EthernetTransmitter.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

// Constructor
EthernetTransmitter::EthernetTransmitter(uint8_t packetHeader, uint16_t packetSize) : enabled(true), packetHeader(packetHeader), packetSize(packetSize) {
    if (packetSize > 1471) {
        throw std::out_of_range("Ethernet packet size cannot exceed 1471 bytes");
    }

    buffer.push_back(packetHeader); // put first byte in

    #ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) throw std::runtime_error("WSAStartup failed");
    #endif


    s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == INVALID_SOCKET) throw std::runtime_error("socket() failed");

    // make socket buffer bigger
    int sBuf = 4 * 1024 * 1024; // 4MB
    if (setsockopt(s, SOL_SOCKET, SO_SNDBUF, reinterpret_cast<const char*>(&sBuf), sizeof sBuf) != 0) {
        throw std::runtime_error("setsockopt() failed");
    }

    #ifdef _WIN32 // print size of socket buffer
        int actual = 0;
        int len = sizeof actual;
        getsockopt(s, SOL_SOCKET, SO_SNDBUF, reinterpret_cast<char*>(&actual), &len);
        std::cout << "socket send buffer: " << actual << " bytes" << std::endl;
    #else
        int actual = 0;
        socklen_t len = sizeof actual;
        getsockopt(s, SOL_SOCKET, SO_SNDBUF, reinterpret_cast<char*>(&actual), &len);
        std::cout << "socket send buffer: " << actual << " bytes" << std::endl;
    #endif

    std::memset(&dest, 0, sizeof dest);
    dest.sin_family = AF_INET;
    dest.sin_port = htons(1234);
    if (inet_pton(AF_INET, "192.168.1.128", &dest.sin_addr) != 1) throw std::runtime_error("bad IP");


    /*WSADATA wsa;
    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) throw std::runtime_error("WSAStartup failed"); // required

    s = socket(AF_INET, SOCK_DGRAM, 0);
    dest.sin_family = AF_INET;
    dest.sin_port = htons(1234);
    if (inet_pton(AF_INET, "192.168.1.128", &dest.sin_addr) != 1) throw std::runtime_error("bad IP");*/
}

// add any data wanted to the packet
void EthernetTransmitter::addPacketData(uint8_t data) {
    if (packetSize == 0 || packetSize > 1468 ) {
        throw std::out_of_range("packet size issue");
    }

    buffer.push_back(data);

    if (buffer.size() >= packetSize + 1u) { // if packet full, send
        this->sendPacket();
    }
}

// add audio sample to buffer
void EthernetTransmitter:: addAudioSample(float sampleLeft, float sampleRight) {
    /*if (packetHeader != 1) {
        throw std::runtime_error("Cannot add sample if not in audio packet mode");
    }

    if (!sampleLeft || !sampleRight) {
        throw std::runtime_error("Sample issue");
    }*/

    int16_t sampleLeftPCM = convertPCM(sampleLeft);
    int16_t sampleRightPCM = convertPCM(sampleRight);

    uint8_t sampleLeftHI = static_cast<uint8_t>(sampleLeftPCM >> 8);
    uint8_t sampleLeftLO = static_cast<uint8_t>(sampleLeftPCM & 0xFF);
    uint8_t sampleRightHI = static_cast<uint8_t>(sampleRightPCM >> 8);
    uint8_t sampleRightLO = static_cast<uint8_t>(sampleRightPCM & 0xFF);

    buffer.push_back(sampleLeftLO);
    buffer.push_back(sampleLeftHI);
    buffer.push_back(sampleRightLO);
    buffer.push_back(sampleRightHI);

    if (packetSize == 0 || packetSize % 4 != 0 || packetSize > 1468 ) {
        throw std::out_of_range("packet size issue");
    }

    if (buffer.size() >= packetSize + 1u) { // if our packet of audio samples is full then send it out
        this->sendPacket();
    }
}

void EthernetTransmitter::sendIQPacket(const int16_t* samples, size_t pairCount) {
    if (pairCount == 0 || pairCount > 367) {
        throw std::out_of_range("IQ packet count must be in range");
    }

    for (size_t sample = 0; sample < pairCount; sample++) { // add all of our iq samples to the buffer
        uint16_t i_converted = convertu14b(samples[sample * 2]); // pick out the i sample and convert to 14bit
        uint16_t q_converted = convertu14b(samples[sample * 2 + 1]); // pick out the q sample and convert to 14bit

        uint8_t iHI = static_cast<uint8_t>(i_converted >> 8);
        uint8_t iLO = static_cast<uint8_t>(i_converted & 0xFF);
        uint8_t qHI = static_cast<uint8_t>(q_converted >> 8);
        uint8_t qLO = static_cast<uint8_t>(q_converted & 0xFF);

        buffer.push_back(iLO);
        buffer.push_back(iHI);
        buffer.push_back(qLO);
        buffer.push_back(qHI);
    }

    this->sendPacket(); // force the packet to send out
}

void EthernetTransmitter:: sendPacket() {
    //sendto(s, buffer, sizeof buffer, 0, (sockaddr*)&dest, sizeof dest);
    int r = sendto(s,
            reinterpret_cast<const char*>(buffer.data()),  // pointer to the bytes
            static_cast<int>(buffer.size()),               // length in bytes (int on Windows)
            0,
            reinterpret_cast<const sockaddr*>(&dest),
        sizeof dest);

    buffer.clear();
    buffer.push_back(packetHeader);
    //if (r == SOCKET_ERROR) std::cerr << "sendto() failed: " << WSAGetLastError() << std::endl;
}

// convert the incoming float value into signed 16 bit PCM format
int16_t EthernetTransmitter::convertPCM(float sample) {

    // Limit audio to valid range
    float limited = std::clamp(
        sample, -1.0f, 1.0f
    );

    // Convert float to signed 16-bit PCM
    int16_t pcm = static_cast<int16_t>(
        std::lround(limited * 32767.0f)
    );

    return pcm;
}

// convert the 16 bit signed PCM iq samples to 14 bit unsigned that works with 14 bit unsigned DAC on fpga. Still fit into 16 bits to remain byte aligned in ethernet transmission for easier processing (saving 2 bits per sample of transmitted bits not worth the added complexity)
uint16_t EthernetTransmitter::convertu14b(int16_t sample) {
    // 1. drop 2 LSBs: -32768..32767  ->  -8192..8191  (arithmetic shift keeps the sign)
    // 2. add 8192:    -8192..8191    ->  0..16383     (offset binary, 0x2000 = zero signal)
    // 3. mask: guarantees the top 2 bits are 0
    return static_cast<uint16_t>(((sample >> 2) + 8192) & 0x3FFF);
}