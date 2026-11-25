
#include "IqWavReader.h"
#include <cstdint>
#include <istream>
#include <ios>
#include <stdexcept>
#include <string>

// Read a 16-bit little-endian value
static uint16_t readU16(std::istream& input) {
    unsigned char bytes[2];

    if (!input.read(reinterpret_cast<char*>(bytes), 2)) {
        throw std::runtime_error("Unexpected end of WAV file");
    }

    return static_cast<uint16_t>(
        bytes[0] | (uint16_t(bytes[1]) << 8)
    );
}

// Read a 32-bit little-endian value
static uint32_t readU32(std::istream& input) {
    unsigned char bytes[4];

    if (!input.read(reinterpret_cast<char*>(bytes), 4)) {
        throw std::runtime_error("Unexpected end of WAV file");
    }

    return uint32_t(bytes[0])
        | (uint32_t(bytes[1]) << 8)
        | (uint32_t(bytes[2]) << 16)
        | (uint32_t(bytes[3]) << 24);
}

// Constructor
IqWavReader::IqWavReader(const std::string& filePath)
    : input(filePath, std::ios::binary),
      sampleRate(0),
      dataBytes(0),
      samplesRead(0) {

    if (!input) {
        throw std::runtime_error("Cannot open input: " + filePath);
    }

    readHeader();
}

// Read and verify the WAV header
void IqWavReader::readHeader() {
    char id[4];

    if (!input.read(id, 4) || std::string(id, 4) != "RIFF") {
        throw std::runtime_error("Not a RIFF WAV file");
    }

    readU32(input); // RIFF file size

    if (!input.read(id, 4) || std::string(id, 4) != "WAVE") {
        throw std::runtime_error("Not a WAVE file");
    }

    bool foundFormat = false;

    while (input.read(id, 4)) {
        uint32_t chunkSize = readU32(input);
        std::string chunk(id, 4);

        if (chunk == "fmt ") {

            if (chunkSize < 16) {
                throw std::runtime_error("Invalid WAV format");
            }

            uint16_t format = readU16(input);
            uint16_t channels = readU16(input);

            sampleRate = readU32(input);

            readU32(input); // Byte rate
            uint16_t blockAlign = readU16(input);
            uint16_t bits = readU16(input);

            if (format != 1 || channels != 2 ||
                bits != 16 || blockAlign != 4 ||
                sampleRate == 0) {
                throw std::runtime_error(
                    "Expected stereo 16-bit PCM I/Q WAV"
                );
            }

            // Skip any additional format information
            input.seekg(
                static_cast<std::streamoff>(chunkSize - 16)
                + (chunkSize & 1u),
                std::ios::cur
            );

            foundFormat = true;
        }
        else if (chunk == "data") {

            if (!foundFormat) {
                throw std::runtime_error(
                    "WAV data found before format"
                );
            }

            if (chunkSize % 4 != 0) {
                throw std::runtime_error(
                    "Incomplete I/Q sample"
                );
            }

            dataBytes = chunkSize;
            return;
        }
        else {
            // Skip chunks we don't need
            input.seekg(
                static_cast<std::streamoff>(chunkSize)
                + (chunkSize & 1u),
                std::ios::cur
            );
        }

        if (!input) {
            throw std::runtime_error("Corrupt WAV header");
        }
    }

    throw std::runtime_error("No WAV data found");
}

uint32_t IqWavReader::getSampleRate() const {
    return sampleRate;
}

uint64_t IqWavReader::getTotalSamples() const {
    return dataBytes / 4;
}

uint64_t IqWavReader::getSamplesRead() const {
    return samplesRead;
}

// Read the next complex I/Q sample
bool IqWavReader::readSample(std::complex<float>& sample) {

    if (samplesRead >= getTotalSamples()) {
        return false;
    }

    int16_t i = static_cast<int16_t>(readU16(input));
    int16_t q = static_cast<int16_t>(readU16(input));

    // Normalize the values to approximately -1 to +1
    sample = std::complex<float>(
        static_cast<float>(i) / 32768.0f,
        static_cast<float>(q) / 32768.0f
    );

    samplesRead++;

    return true;
}

// read next iq sample but dont convert to float
bool IqWavReader::readRawSample(int16_t &i, int16_t &q) {
    if (samplesRead >= getTotalSamples()) {
        return false;
    }

    i = static_cast<int16_t>(readU16(input));
    q = static_cast<int16_t>(readU16(input));

    samplesRead++;

    return true;
}
