
#ifndef SDR_CAPSTONE_AUDIOWAVWRITER_H
#define SDR_CAPSTONE_AUDIOWAVWRITER_H

#include <cstdint>
#include <fstream>
#include <string>

class AudioWavWriter {
private:
    std::ofstream output;
    uint32_t sampleRate;
    uint32_t samplesWritten;
    uint64_t clippedSamples;
    bool closed;

    void writeHeader(uint32_t sampleCount);

public:
    AudioWavWriter(const std::string& filePath,
                   uint32_t sampleRate);
    ~AudioWavWriter();

    AudioWavWriter(const AudioWavWriter&) = delete;
    AudioWavWriter& operator=(const AudioWavWriter&) = delete;

    void writeSample(float sample);
    void close();

    uint32_t getSamplesWritten() const;
    uint64_t getClippedSamples() const;
};

#endif // SDR_CAPSTONE_AUDIOWAVWRITER_H
