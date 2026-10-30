
#include "AudioWavWriter.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {

// Write a 16-bit value in little-endian format
void writeU16(std::ostream& out, uint16_t value) {
    const char bytes[2] = {
        static_cast<char>(value & 0xFF),
        static_cast<char>((value >> 8) & 0xFF)
    };

    out.write(bytes, 2);
}

// Write a 32-bit value in little-endian format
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

// Constructor
AudioWavWriter::AudioWavWriter(
    const std::string& filePath,
    uint32_t sampleRate,
    uint16_t channels)
    : output(filePath, std::ios::binary),
      sampleRate(sampleRate),
      channels(channels),
      samplesWritten(0),
      clippedSamples(0),
      closed(false) {

    if (!output) {
        throw std::runtime_error(
            "Cannot create output: " + filePath
        );
    }

    // Support mono and stereo
    if (channels != 1 && channels != 2) {
        throw std::invalid_argument(
            "Audio must be mono or stereo"
        );
    }

    uint32_t blockAlign = channels * 2;

    if (sampleRate == 0 ||
        sampleRate >
        std::numeric_limits<uint32_t>::max() / blockAlign) {
        throw std::invalid_argument(
            "Invalid audio sample rate"
        );
    }

    // Write placeholder WAV header
    writeHeader(0);
}

// Destructor
AudioWavWriter::~AudioWavWriter() {
    if (!closed) {
        try {
            close();
        }
        catch (...) {
            // Close explicitly to detect errors
        }
    }
}

// Write WAV file header
void AudioWavWriter::writeHeader(uint32_t sampleCount) {

    uint32_t blockAlign = channels * 2;

    // Check maximum WAV file size
    if (sampleCount >
        (std::numeric_limits<uint32_t>::max() - 36)
        / blockAlign) {
        throw std::runtime_error(
            "Audio file too large"
        );
    }

    uint32_t dataBytes = sampleCount * blockAlign;

    // RIFF header
    output.write("RIFF", 4);
    writeU32(output, 36 + dataBytes);

    output.write("WAVE", 4);

    // Format chunk
    output.write("fmt ", 4);
    writeU32(output, 16);

    writeU16(output, 1);        // PCM
    writeU16(output, channels); // Mono or stereo

    writeU32(output, sampleRate);

    // Byte rate = sample rate * channels * 2
    writeU32(output, sampleRate * blockAlign);

    writeU16(output, static_cast<uint16_t>(blockAlign));
    writeU16(output, 16); // Bits per sample

    // Data chunk
    output.write("data", 4);
    writeU32(output, dataBytes);

    if (!output) {
        throw std::runtime_error(
            "Failed to write WAV header"
        );
    }
}

// Convert and write one floating-point PCM value
void AudioWavWriter::writePCM(float sample) {

    // Count clipped samples
    if (sample > 1.0f || sample < -1.0f) {
        clippedSamples++;
    }

    // Limit audio to valid range
    float limited = std::clamp(
        sample, -1.0f, 1.0f
    );

    // Convert float to signed 16-bit PCM
    int16_t pcm = static_cast<int16_t>(
        std::lround(limited * 32767.0f)
    );

    // Write PCM value
    writeU16(output, static_cast<uint16_t>(pcm));
}

// Write one mono audio sample
void AudioWavWriter::writeSample(float sample) {

    if (closed) {
        throw std::runtime_error(
            "WAV file is closed"
        );
    }

    if (channels != 1) {
        throw std::runtime_error(
            "Writer is not configured for mono"
        );
    }

    if (!std::isfinite(sample)) {
        throw std::runtime_error(
            "Invalid audio sample"
        );
    }

    if (samplesWritten >=
        (std::numeric_limits<uint32_t>::max() - 36)
        / (channels * 2)) {
        throw std::runtime_error(
            "Audio file too large"
        );
    }

    writePCM(sample);

    if (!output) {
        throw std::runtime_error(
            "Failed to write audio"
        );
    }

    samplesWritten++;
}

// Write one stereo audio frame
void AudioWavWriter::writeStereoSample(
    float left,
    float right) {

    if (closed) {
        throw std::runtime_error(
            "WAV file is closed"
        );
    }

    if (channels != 2) {
        throw std::runtime_error(
            "Writer is not configured for stereo"
        );
    }

    if (!std::isfinite(left) ||
        !std::isfinite(right)) {
        throw std::runtime_error(
            "Invalid stereo audio sample"
        );
    }

    if (samplesWritten >=
        (std::numeric_limits<uint32_t>::max() - 36)
        / (channels * 2)) {
        throw std::runtime_error(
            "Audio file too large"
        );
    }

    // Stereo WAV uses interleaved samples
    // Left, Right, Left, Right...
    writePCM(left);
    writePCM(right);

    if (!output) {
        throw std::runtime_error(
            "Failed to write stereo audio"
        );
    }

    // Count one complete stereo frame
    samplesWritten++;
}

// Finalize WAV file
void AudioWavWriter::close() {

    if (closed) return;

    // Return to beginning to update header
    output.seekp(0, std::ios::beg);

    if (!output) {
        throw std::runtime_error(
            "Cannot update WAV header"
        );
    }

    writeHeader(samplesWritten);

    output.close();

    if (output.fail()) {
        throw std::runtime_error(
            "Failed to finish WAV file"
        );
    }

    closed = true;
}

// Return number of audio frames written
uint32_t AudioWavWriter::getSamplesWritten() const {
    return samplesWritten;
}

// Return total clipped PCM values
uint64_t AudioWavWriter::getClippedSamples() const {
    return clippedSamples;
}
