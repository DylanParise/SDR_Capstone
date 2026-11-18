
#include "EthernetTransmitter.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <ostream>
#include <stdexcept>
//#include <winsock2.h>
//#include <ws2tcpip.h>
#include <iostream>

// Constructor
EthernetTransmitter::EthernetTransmitter(uint8_t packetHeader, uint16_t packetSize) : enabled(true), packetHeader(packetHeader), packetSize(packetSize) {
    if (packetSize > 1471) {
        throw std::out_of_range("Ethernet packet size cannot exceed 1471 bytes");
    }

    audioBuffer.push_back(packetHeader); // put first byte in

    #ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) throw std::runtime_error("WSAStartup failed");
    #endif


    s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == INVALID_SOCKET) throw std::runtime_error("socket() failed");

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

// add audio sample to buffer
void EthernetTransmitter:: addSample(float sampleLeft, float sampleRight) {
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

    audioBuffer.push_back(sampleLeftLO);
    audioBuffer.push_back(sampleLeftHI);
    audioBuffer.push_back(sampleRightLO);
    audioBuffer.push_back(sampleRightHI);

    if (packetSize == 0 || packetSize % 4 != 0 || packetSize > 1468 ) {
        throw std::out_of_range("packet size issue");
    }

    if (audioBuffer.size() >= packetSize + 1u) {
        //sendto(s, audioBuffer, sizeof audioBuffer, 0, (sockaddr*)&dest, sizeof dest);
        int r = sendto(s,
                reinterpret_cast<const char*>(audioBuffer.data()),  // pointer to the bytes
                static_cast<int>(audioBuffer.size()),               // length in bytes (int on Windows)
                0,
                reinterpret_cast<const sockaddr*>(&dest),
            sizeof dest);

        audioBuffer.clear();
        audioBuffer.push_back(packetHeader);
        //if (r == SOCKET_ERROR) std::cerr << "sendto() failed: " << WSAGetLastError() << std::endl;
    }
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