
#ifndef SDR_CAPSTONE_AUDIOWAVWRITER_H
#define SDR_CAPSTONE_AUDIOWAVWRITER_H

#include <cstdint>
#include <fstream>
#include <string>

class AudioWavWriter {
private:
    std::ofstream output;

    uint32_t sampleRate;
    uint16_t channels;

    uint32_t samplesWritten;
    uint64_t clippedSamples;

    bool closed;

    // Write WAV file header
    void writeHeader(uint32_t sampleCount);

    // Convert float audio to 16-bit PCM
    void writePCM(float sample);

public:
    // Constructor (defaults to mono)
    AudioWavWriter(
        const std::string& filePath,
        uint32_t sampleRate,
        uint16_t channels = 1
    );

    ~AudioWavWriter();

    AudioWavWriter(const AudioWavWriter&) = delete;
    AudioWavWriter& operator=(const AudioWavWriter&) = delete;

    // Write one mono audio sample
    void writeSample(float sample);

    // Write one stereo frame (Left and Right)
    void writeStereoSample(float left, float right);

    // Finalize WAV file
    void close();

    // Getters
    uint32_t getSamplesWritten() const;
    uint64_t getClippedSamples() const;
};

#endif // SDR_CAPSTONE_AUDIOWAVWRITER_H
