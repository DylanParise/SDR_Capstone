#ifndef SDR_CAPSTONE_TUNER_H
#define SDR_CAPSTONE_TUNER_H
#include <complex>


class Tuner {
private:
    float centerFrequency;
    float tunedFrequency;
    float sampleRate;
    float phase;
    float frequencyOffset;
    float phaseIncrement;


public:
    Tuner(float centerFrequency, float tunedFrequency, float sampleRate);
    float getTunedFrequency();
    float getSampleRate();
    float getPhase();
    float getCenterFrequency();
    float getFrequencyOffset();
    float getPhaseIncrement();
    void setTunedFrequency(float tunedFrequency);
    std::complex<float> getOscillator();
    std::complex<float> tune(std::complex<float> sample);
};


#endif //SDR_CAPSTONE_TUNER_H
