
#include "AudioWavWriter.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {

void writeU16(std::ostream& out, uint16_t value) {
    const char bytes[2] = {
        static_cast<char>(value & 0xFF),
        static_cast<char>((value >> 8) & 0xFF)
    };
    out.write(bytes, 2);
}

void writeU32(std::ostream& out, uint32_t value) {
    const char bytes[4] = {
        static_cast<char>(value & 0xFF),
        static_cast<char>((value >> 8) & 0xFF),
        static_cast<char>((value >> 16) & 0xFF),
        static_cast<char>((value >> 24) & 0xFF)
    };
    out.write(bytes, 4);
}

}

AudioWavWriter::AudioWavWriter(
    const std::string& filePath,
    uint32_t sampleRate)
    : output(filePath, std::ios::binary),
      sampleRate(sampleRate),
      samplesWritten(0),
      clippedSamples(0),
      closed(false) {

    if (!output) {
        throw std::runtime_error(
            "Cannot create output: " + filePath
        );
    }

    if (sampleRate == 0 ||
        sampleRate > std::numeric_limits<uint32_t>::max() / 2) {
        throw std::invalid_argument("Invalid audio sample rate");
    }

    writeHeader(0);
}

AudioWavWriter::~AudioWavWriter() {
    if (!closed) {
        try {
            close();
        } catch (...) {
            // Close explicitly to detect errors.
        }
    }
}

void AudioWavWriter::writeHeader(uint32_t sampleCount) {
    if (sampleCount >
        (std::numeric_limits<uint32_t>::max() - 36) / 2) {
        throw std::runtime_error("Audio file too large");
    }

    uint32_t dataBytes = sampleCount * 2;

    output.write("RIFF", 4);
    writeU32(output, 36 + dataBytes);

    output.write("WAVE", 4);
    output.write("fmt ", 4);
    writeU32(output, 16);

    writeU16(output, 1); // PCM
    writeU16(output, 1); // Mono

    writeU32(output, sampleRate);
    writeU32(output, sampleRate * 2);

    writeU16(output, 2);  // Block alignment
    writeU16(output, 16); // Bits per sample

    output.write("data", 4);
    writeU32(output, dataBytes);

    if (!output) {
        throw std::runtime_error("Failed to write WAV header");
    }
}

void AudioWavWriter::writeSample(float sample) {
    if (closed) {
        throw std::runtime_error("WAV file is closed");
    }

    if (!std::isfinite(sample)) {
        throw std::runtime_error("Invalid audio sample");
    }

    if (samplesWritten >=
        (std::numeric_limits<uint32_t>::max() - 36) / 2) {
        throw std::runtime_error("Audio file too large");
    }

    if (sample > 1.0f || sample < -1.0f) {
        clippedSamples++;
    }

    float limited = std::clamp(sample, -1.0f, 1.0f);

    int16_t pcm = static_cast<int16_t>(
        std::lround(limited * 32767.0f)
    );

    writeU16(output, static_cast<uint16_t>(pcm));

    if (!output) {
        throw std::runtime_error("Failed to write audio");
    }

    samplesWritten++;
}

void AudioWavWriter::close() {
    if (closed) return;

    output.seekp(0, std::ios::beg);

    if (!output) {
        throw std::runtime_error("Cannot update WAV header");
    }

    writeHeader(samplesWritten);
    output.close();

    if (output.fail()) {
        throw std::runtime_error("Failed to finish WAV file");
    }

    closed = true;
}

uint32_t AudioWavWriter::getSamplesWritten() const {
    return samplesWritten;
}

uint64_t AudioWavWriter::getClippedSamples() const {
    return clippedSamples;
}
