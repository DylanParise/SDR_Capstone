
#include "EthernetTransmitter.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <winsock2.h>
#include <ws2tcpip.h>

// Constructor
EthernetTransmitter::EthernetTransmitter(uint8_t packetHeader, uint16_t packetSize) : enabled(true), packetHeader(packetHeader), packetSize(packetSize) {
    if (packetSize > 1471) {
        throw std::out_of_range("Ethernet packet size cannot exceed 1471 bytes");
    }

    audioBuffer.push_back(packetHeader); // put first byte in

    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa); // required

    s = socket(AF_INET, SOCK_DGRAM, 0);
    dest.sin_family = AF_INET;
    dest.sin_port = htons(1234);
    inet_pton(AF_INET, "192.168.1.10", &dest.sin_addr);
}

// add audio sample to buffer
void EthernetTransmitter:: addSample(float sampleLeft, float sampleRight) {
    if (packetHeader != 1) {
        throw std::runtime_error("Cannot add sample if not in audio packet mode");
    }

    if (!sampleLeft || !sampleRight) {
        throw std::runtime_error("Sample issue");
    }

    int16_t sampleLeftPCM = convertPCM(sampleLeft);
    int16_t sampleRightPCM = convertPCM(sampleRight);

    uint8_t sampleLeftHI = static_cast<uint8_t>(sampleLeftPCM >> 8);
    uint8_t sampleLeftLO = static_cast<uint8_t>(sampleLeftPCM & 0xFF);
    uint8_t sampleRightHI = static_cast<uint8_t>(sampleRightPCM >> 8);
    uint8_t sampleRightLO = static_cast<uint8_t>(sampleRightPCM & 0xFF);

    audioBuffer.push_back(sampleLeftHI);
    audioBuffer.push_back(sampleLeftLO);
    audioBuffer.push_back(sampleRightHI);
    audioBuffer.push_back(sampleRightLO);

    if (audioBuffer.size() >= packetSize + 1) {
        //sendto(s, audioBuffer, sizeof audioBuffer, 0, (sockaddr*)&dest, sizeof dest);
        sendto(s,
                reinterpret_cast<const char*>(audioBuffer.data()),  // pointer to the bytes
                static_cast<int>(audioBuffer.size()),               // length in bytes (int on Windows)
                0,
                reinterpret_cast<const sockaddr*>(&dest),
            sizeof dest);

        audioBuffer.clear();
        audioBuffer.push_back(packetHeader);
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