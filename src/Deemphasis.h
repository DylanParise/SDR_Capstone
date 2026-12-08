
#ifndef SDR_CAPSTONE_DEEMPHASIS_H
#define SDR_CAPSTONE_DEEMPHASIS_H

class Deemphasis {
private:
    float timeConstant;
    float alpha;
    float previousOutput;
    float sampleRate;

public:
    Deemphasis(float sampleRate, float timeConstant);

    void setTimeConstant(float timeConstant);
    float getTimeConstant();

    float process(float sample);

    void reset();
};

#endif // SDR_CAPSTONE_DEEMPHASIS_H
