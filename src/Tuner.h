#ifndef SDR_CAPSTONE_TUNER_H
#define SDR_CAPSTONE_TUNER_H


class Tuner {
private:
    float centerFrequency;
    float tunedFrequency;
    float sampleRate;
    float phase;
    float frequencyOffset;

public:
    Tuner(float centerFrequency, float tunedFrequency, float sampleRate);
    float getTunedFrequency();
    float getSampleRate();
    float getPhase();
    float getCenterFrequency();
    float getFrequencyOffset();
};


#endif //SDR_CAPSTONE_TUNER_H
