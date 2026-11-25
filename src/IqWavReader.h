
#ifndef SDR_CAPSTONE_IQWAVREADER_H
#define SDR_CAPSTONE_IQWAVREADER_H

#include <complex>
#include <cstdint>
#include <fstream>
#include <string>

class IqWavReader {
private:
    std::ifstream input;

    uint32_t sampleRate;
    uint32_t dataBytes;
    uint64_t samplesRead;

    void readHeader();

public:
    IqWavReader(const std::string& filePath);

    uint32_t getSampleRate() const;
    uint64_t getTotalSamples() const;
    uint64_t getSamplesRead() const;

    bool readSample(std::complex<float>& sample);

    bool readRawSample(int16_t &i, int16_t &q);
};

#endif // SDR_CAPSTONE_IQWAVREADER_H
