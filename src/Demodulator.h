#ifndef SDR_CAPSTONE_DEMODULATOR_H
#define SDR_CAPSTONE_DEMODULATOR_H

#include <complex>

class Demodulator {

private:
    std::complex<float> previousSample;
    float sampleRate;
    bool firstSample;

public:
    Demodulator(float sampleRate);
    float process(std::complex<float> sample);
};

#endif // SDR_CAPSTONE_DEMODULATOR_H