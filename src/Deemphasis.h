
#ifndef SDR_CAPSTONE_DEEMPHASIS_H
#define SDR_CAPSTONE_DEEMPHASIS_H

class Deemphasis {
private:
    float alpha;
    float previousOutput;

public:
    Deemphasis(float sampleRate, float timeConstant);

    float process(float sample);

    void reset();
};

#endif // SDR_CAPSTONE_DEEMPHASIS_H
